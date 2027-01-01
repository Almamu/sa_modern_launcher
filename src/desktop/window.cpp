#include "window.hpp"
#include "presentation/view_model.hpp"
#include <QtWidgets>
static void initBanner() {
    Q_INIT_RESOURCE(banner);
}
namespace sa {
class StatusSymbol final : public QWidget {
    QTimer timer;
    int angle = 0;
    bool warning = false;

  public:
    StatusSymbol() {
        setFixedSize(20, 20);
        connect(&timer, &QTimer::timeout, this, [this] {
            angle = (angle + 24) % 360;
            update();
        });
    }
    void setState(const Snapshot &s) {
        warning = s.play() || s.phase == Phase::Blocked || s.phase == Phase::Timeout;
        bool visible = s.phase != Phase::Download && s.phase != Phase::Streaming;
        setVisible(visible);
        if (visible && !s.retry())
            timer.start(60);
        else
            timer.stop();
        update();
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        if (timer.isActive()) {
            p.setPen(QPen(palette().mid(), 3));
            p.drawEllipse(QRectF(2, 2, 16, 16));
            p.setPen(QPen(palette().highlight(), 3, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(QRectF(2, 2, 16, 16), -angle * 16, 160 * 16);
        } else {
            p.setPen(Qt::NoPen);
            p.setBrush(warning ? QColor("#ffcf62") : QColor("#b42328"));
            p.drawEllipse(rect());
            p.setPen(warning ? Qt::black : Qt::white);
            auto f = font();
            f.setBold(true);
            p.setFont(f);
            p.drawText(rect(), Qt::AlignCenter, "!");
        }
    }
};
Window::Window(Style style) : platform(style) {
    setWindowTitle("sa_modern Launcher");
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(22, 20, 22, 18);
    layout->setSpacing(10);
    auto label = [&] {
        auto l = new QLabel;
        l->setWordWrap(true);
        l->setTextFormat(Qt::PlainText);
        layout->addWidget(l);
        return l;
    };
    auto heading = new QHBoxLayout;
    layout->addLayout(heading);
    symbol = new StatusSymbol;
    heading->addWidget(symbol);
    title = new QLabel;
    title->setTextFormat(Qt::PlainText);
    title->setWordWrap(true);
    heading->addWidget(title, 1);
    auto font = title->font();
    font.setBold(true);
    font.setPointSizeF(font.pointSizeF() * 1.25);
    title->setFont(font);
    body = label();
    progress = new QProgressBar;
    progress->setTextVisible(false);
    progress->setFixedHeight(7);
    layout->addWidget(progress);
    note = label();
    // Byte counts and percentages change on every tick. Keep their row one
    // line high and let the static title and body determine the dialog width.
    note->setWordWrap(false);
    note->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    auto row = new QHBoxLayout;
    layout->addLayout(row);
    row->addStretch();
    auto button = [&](QString text, Command c) {
        auto b = new QPushButton(text);
        b->setFocusPolicy(Qt::StrongFocus);
        b->setAutoDefault(style != Style::Mac);
        connect(b, &QPushButton::clicked, this, [this, c] {
            if (send)
                send(c);
        });
        return b;
    };
    importButton = button(tr("Import…"), Command::Import);
    settings = button(tr("Settings…"), Command::Settings);
    row->addWidget(settings);
    auto shortcut = new QShortcut(this);
    auto keys = QKeySequence::keyBindings(QKeySequence::Preferences);
    const QKeySequence preferencesKey(Qt::CTRL | Qt::Key_Comma);
    if (!keys.contains(preferencesKey))
        keys << preferencesKey;
    shortcut->setKeys(keys);
    connect(shortcut, &QShortcut::activated, this, [this] {
        if (home && !findChild<QPushButton *>("homeSettings")->isEnabled())
            return;
        if (send)
            send(Command::Settings);
    });
    retry = button(tr("Retry"), Command::Retry);
    retry->setDefault(true);
    if (style == Style::Gnome)
        retry->setStyleSheet(
            "QPushButton {color:white;background:#1c64c5;border-radius:8px;padding:8px "
            "18px;font-weight:bold;} QPushButton:focus{border:2px solid #144e98;} "
            "QPushButton:pressed{background:#154f91;}");
    play = button(tr("Play installed"), Command::Play);
    quit = button(style == Style::Windows ? tr("Exit") : tr("Quit"), Command::Close);
    if (style == Style::Windows) {
        row->addWidget(retry);
        row->addWidget(play);
        row->addWidget(importButton);
        row->addWidget(quit);
    } else {
        row->addWidget(quit);
        row->addWidget(play);
        row->addWidget(importButton);
        row->addWidget(retry);
        setTabOrder(quit, play);
        setTabOrder(play, retry);
    }
    connect(new QShortcut(QKeySequence::Quit, this), &QShortcut::activated, this, &Window::reject);
    setMinimumWidth(420);
}
class TitleBar final : public QLabel {
  public:
    using QLabel::QLabel;
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton && window()->windowHandle())
            window()->windowHandle()->startSystemMove();
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton)
            window()->isMaximized() ? window()->showNormal() : window()->showMaximized();
    }
};
class VersionPicker final : public QComboBox {
    void keyPressEvent(QKeyEvent *event) override {
        if (event->key() == Qt::Key_Down && event->modifiers() == Qt::AltModifier)
            showPopup();
        else
            QComboBox::keyPressEvent(event);
    }
    void wheelEvent(QWheelEvent *event) override {
        // Scrolling the changelog must never inadvertently commit a new version.
        event->ignore();
    }
};
class Window::HomePane final : public QWidget {
    Window *owner;
    HomeView last;
    QLabel *banner, *installation, *headline, *detail;
    QProgressBar *progress;
    QTextEdit *notes;
    QComboBox *versions;
    QPushButton *primary, *secondary, *tool, *preferences;
    QWidget *status;
    QVBoxLayout *reading;
    QList<QPushButton *> copyButtons;
    QScrollArea *copyArea;
    QVBoxLayout *copyLayout;
    QPixmap artwork;
    bool returnToPlay = false;
    void updateChoices(const HomeView &v) {
        if (v.versions != last.versions) {
            const QSignalBlocker blocker(versions);
            versions->clear();
            int selected = -1;
            for (const auto &row : v.versions) {
                if (row.selected)
                    selected = versions->count();
                auto text = row.label;
                if (!row.availability.isEmpty())
                    text += "   ·   " + row.availability;
                versions->addItem(text);
            }
            versions->setCurrentIndex(selected);
        }
        copyArea->setVisible(!v.copies.empty());
        const int rowHeight = std::max(34, primary->fontMetrics().height() + 16);
        copyArea->setFixedHeight(int(std::min<size_t>(2, v.copies.size())) * rowHeight);
        while (copyButtons.size() > qsizetype(v.copies.size())) {
            auto b = copyButtons.takeLast();
            b->hide();
            b->deleteLater();
        }
        for (size_t i = 0; i < v.copies.size(); ++i) {
            const auto &row = v.copies[i];
            if (i == size_t(copyButtons.size())) {
                auto b = new QPushButton;
                b->setObjectName(QString("copy%1").arg(i));
                b->setCheckable(true);
                b->setAutoDefault(false);
                b->setFocusPolicy(Qt::StrongFocus);
                b->setFixedHeight(rowHeight);
                connect(b, &QPushButton::clicked, this, [this, i] {
                    if (i >= last.copies.size())
                        return;
                    copyButtons[i]->setChecked(last.copies[i].selected);
                    if (owner->choose)
                        owner->choose(last.copies[i].choice);
                });
                copyButtons.append(b);
                copyLayout->addWidget(b);
            }
            auto b = copyButtons[i];
            auto text = row.label + "    " + row.availability;
            b->setAccessibleName(text);
            b->setText((row.selected ? "✓  " : "") + text);
            b->setChecked(row.selected);
            b->setEnabled(v.selectable);
        }
    }

    void resizeEvent(QResizeEvent *) override {
        const int heightLimit = std::min(width() / 3, std::max(64, height() - 445));
        banner->setFixedHeight(heightLimit);
        const auto scale = devicePixelRatioF();
        auto scaled = artwork.scaled(qRound(width() * scale), qRound(heightLimit * scale),
                                     Qt::KeepAspectRatio, Qt::SmoothTransformation);
        scaled.setDevicePixelRatio(scale);
        banner->setPixmap(scaled);
        layout()->activate();
    }
    void send(Command cmd) {
        if (owner->send)
            owner->send(cmd);
    }

    void updateNotes(const HomeView &v) {
        if (last.notes == v.notes && last.date == v.date && last.game == v.game)
            return;
        auto bar = notes->verticalScrollBar();
        const int offset = last.game == v.game ? bar->value() : 0;
        notes->clear();
        QTextCursor cursor(notes->document());
        auto insert = [&](QString value, bool bold, int pts, int margin) {
            QTextBlockFormat block;
            block.setTopMargin(margin);
            if (!cursor.atStart())
                cursor.insertBlock(block);
            QTextCharFormat style;
            if (bold)
                style.setFontWeight(QFont::Bold);
            if (pts)
                style.setFontPointSize(pts);
            cursor.insertText(value, style);
        };
        insert(v.date, false, 10, 0);
        insert(v.game, true, 17, 4);
        for (auto &block : v.notes) {
            bool heading = block.kind == NoteBlock::Heading;
            insert(block.kind == NoteBlock::Item ? " •  " + block.text : block.text, heading, 0,
                   heading ? 10 : 4);
        }
        bar->setValue(offset);
    }

  public:
    HomePane(Window *window, Style style) : QWidget(window), owner(window) {
        initBanner();
        auto root = new QVBoxLayout(this);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);
        auto label = [](const char *id) {
            auto l = new QLabel;
            l->setObjectName(id);
            l->setTextFormat(Qt::PlainText);
            l->setWordWrap(true);
            l->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
            return l;
        };
        auto button = [](const char *id) {
            auto b = new QPushButton;
            b->setObjectName(id);
            b->setFocusPolicy(Qt::StrongFocus);
            b->setAutoDefault(false);
            return b;
        };
        preferences = button("homeSettings");
        preferences->setText(tr("Settings"));
        preferences->setAccessibleName(preferences->text());
        connect(preferences, &QPushButton::clicked, this, [this] { send(Command::Settings); });
        if (style == Style::Gnome) {
            auto header = new QHBoxLayout;
            header->setContentsMargins(10, 7, 10, 7);
            header->addWidget(preferences);
            auto caption = new TitleBar(window->windowTitle());
            caption->setAlignment(Qt::AlignCenter);
            caption->setStyleSheet("font-weight: bold;");
            header->addWidget(caption, 1);
            auto close = button("homeClose");
            close->setText("×");
            close->setFixedSize(26, 26);
            close->setStyleSheet("QPushButton {background:palette(midlight); border:2px solid "
                                 "transparent; border-radius:13px;font-size:17px;} "
                                 "QPushButton:focus{border-color:palette(highlight);}");
            close->setAccessibleName(tr("Close"));
            connect(close, &QPushButton::clicked, window, &Window::reject);
            header->addSpacing(preferences->sizeHint().width() - close->width());
            header->addWidget(close);
            root->addLayout(header);
        }
        artwork.load(":/branding/banner.png");
        banner = new QLabel;
        banner->setObjectName("banner");
        banner->setFixedHeight(180);
        banner->setPixmap(artwork);
        banner->setStyleSheet("background: #ffd3b9;");
        banner->setAccessibleName(window->windowTitle());
        banner->setAlignment(Qt::AlignCenter);
        banner->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        root->addWidget(banner);
        auto info = new QHBoxLayout;
        info->setContentsMargins(20, 10, 20, 10);
        installation = label("installation");
        info->addWidget(installation, 1);
        if (style != Style::Gnome)
            info->addWidget(preferences);
        root->addLayout(info);
        reading = new QVBoxLayout;
        reading->setContentsMargins(20, 8, 20, 10);
        notes = new QTextEdit;
        notes->setObjectName("homeNotes");
        notes->setReadOnly(true);
        notes->setAcceptRichText(false);
        notes->setTabChangesFocus(true);
        notes->setAccessibleName(tr("Game changelog"));
        notes->setMinimumHeight(60);
        notes->setStyleSheet("QTextEdit {border:1px solid transparent;} QTextEdit:focus "
                             "{border-color:palette(highlight);}");
        reading->addWidget(notes, 1);
        tool = button("notesAction");
        reading->addWidget(tool, 0, Qt::AlignLeft);
        copyArea = new QScrollArea;
        copyArea->setFrameShape(QFrame::NoFrame);
        copyArea->setWidgetResizable(true);
        copyArea->setFocusPolicy(Qt::NoFocus);
        copyArea->setAccessibleName(tr("Choose a copy"));
        auto content = new QWidget;
        copyLayout = new QVBoxLayout(content);
        copyLayout->setSpacing(0);
        copyLayout->setContentsMargins(0, 0, 0, 0);
        copyArea->setWidget(content);
        reading->addWidget(copyArea);
        root->addLayout(reading, 1);
        status = new QWidget;
        auto line = new QHBoxLayout(status);
        line->setContentsMargins(20, 10, 20, 10);
        auto summary = new QVBoxLayout;
        summary->setSpacing(3);
        headline = label("homeHeadline");
        headline->setStyleSheet("font-weight: bold;");
        detail = label("homeDetail");
        summary->addWidget(headline);
        summary->addWidget(detail);
        progress = new QProgressBar;
        progress->setObjectName("homeProgress");
        progress->setTextVisible(false);
        progress->setFixedHeight(8);
        summary->addWidget(progress);
        line->addLayout(summary, 1);
        secondary = button("homeSecondary");
        line->addWidget(secondary);
        status->setMinimumHeight(86);
        root->addWidget(status);
        auto foot = new QHBoxLayout;
        foot->setContentsMargins(20, 8, 20, 18);
        foot->setSpacing(16);
        auto field = new QVBoxLayout;
        versions = new VersionPicker;
        versions->setObjectName("versions");
        versions->setFocusPolicy(Qt::StrongFocus);
        connect(versions, &QComboBox::activated, this, [this](int index) {
            if (index < 0 || size_t(index) >= last.versions.size() || !last.selectable)
                return;
            auto id = last.versions[index].choice;
            // Keep the committed row displayed until persistence has succeeded.
            for (size_t n = 0; n < last.versions.size(); ++n)
                if (last.versions[n].selected)
                    versions->setCurrentIndex(int(n));
            if (owner->choose)
                owner->choose(id);
        });
        versions->setAccessibleName(tr("Game version"));
        versions->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        versions->setMinimumHeight(36);
        auto versionLabel = new QLabel(tr("Game version"));
        versionLabel->setBuddy(versions);
        field->addWidget(versionLabel);
        field->addWidget(versions);
        foot->addLayout(field, 2);
        primary = button("homePlay");
        primary->setDefault(true);
        primary->setMinimumHeight(36);
        primary->setStyleSheet(
            "QPushButton {background:#1260ba; color:white; font-weight:bold; border:2px solid "
            "transparent; border-radius:6px; padding:4px 12px;} "
            "QPushButton:focus{border-color:#062345;} QPushButton:pressed{background:#104984;} "
            "QPushButton:disabled{background:#dce1e8; color:#525c69;}");
        foot->addWidget(primary, 1, Qt::AlignBottom);
        root->addLayout(foot);
        connect(primary, &QPushButton::clicked, this, [this] {
            returnToPlay = true;
            send(last.primary.command);
        });
        connect(secondary, &QPushButton::clicked, this, [this] { send(last.secondary.command); });
        connect(tool, &QPushButton::clicked, this, [this] { send(last.notesAction.command); });
    }

    void updateView(const Snapshot &s) {
        auto v = presentHome(s);
        auto apply = [](QPushButton *b, const HomeAction &a) {
            b->setText(a.text);
            b->setAccessibleName(a.text);
            b->setEnabled(a.enabled);
            b->setVisible(!a.text.isEmpty());
        };
        installation->setText(v.installation);
        preferences->setEnabled(v.settings);
        versions->setEnabled(v.selectable);
        versions->setPlaceholderText(v.version);
        updateChoices(v);
        updateNotes(v);
        headline->setText(v.headline);
        detail->setText(v.detail);
        status->setStyleSheet(v.severity == HomeView::Warning ? "background:#fff5df;color:#603b00;"
                              : v.severity == HomeView::Error ? "background:#fff0ee;color:#8e261d;"
                                                              : "");
        progress->setVisible(v.percent.has_value());
        if (v.percent) {
            progress->setAccessibleName(v.headline);
            progress->setRange(0, *v.percent < 0 ? 0 : 100);
            if (*v.percent >= 0)
                progress->setValue(*v.percent);
        }
        apply(primary, v.primary);
        apply(secondary, v.secondary);
        apply(tool, v.notesAction);
        if (returnToPlay && !v.settings && v.secondary.command == Command::Cancel && last.settings)
            secondary->setFocus();
        if (returnToPlay && v.settings && (v.primary.enabled || !v.secondary.text.isEmpty())) {
            (v.primary.enabled ? primary : secondary)->setFocus();
            returnToPlay = false;
        }
        last = std::move(v);
    }
};
void Window::reject() {
    if (send)
        send(Command::Close);
    if (!home)
        QDialog::reject();
}
void Window::render(const Snapshot &s) {
    if (s.home) {
        if (!home) {
            for (auto child : findChildren<QWidget *>(Qt::FindDirectChildrenOnly))
                child->hide();
            retry->setDefault(false);
            auto box = static_cast<QVBoxLayout *>(layout());
            while (auto item = box->takeAt(0))
                delete item;
            box->setContentsMargins(0, 0, 0, 0);
            configureHome(*this, platform);
            home = new HomePane(this, platform);
            box->addWidget(home);
            resize(QSize(650, 735).boundedTo(screen()->availableGeometry().size() - QSize(36, 60)));
        }
        home->updateView(s);
        return;
    }
    const auto transfer = [](Phase phase) {
        return phase == Phase::Download || phase == Phase::Streaming;
    };
    const bool transferring = transfer(s.phase);
    if (transferring) {
        const int maximum = s.total ? 100 : 0;
        if (progress->maximum() != maximum)
            progress->setRange(0, maximum);
        auto bytes = [](uint64_t n) {
            return QLocale().formattedDataSize(n, 1, QLocale::DataSizeSIFormat);
        };
        if (s.total) {
            int percent = int(100.0 * s.received / s.total);
            progress->setValue(percent);
            note->setText(
                tr("%1 of %2    %3%").arg(bytes(s.received), bytes(s.total)).arg(percent));
        } else
            note->setText(tr("%1 received").arg(bytes(s.received)));
        // A stream may acquire its total partway through the same download.
        // Leave the native window and its layout alone during progress updates.
        if (transfer(last.phase) && last.target == s.target && last.local == s.local) {
            last = s;
            return;
        }
    }
    static_cast<StatusSymbol *>(symbol)->setState(s);
    auto view = present(s);
    title->setText(view.title);
    if (s.phase == Phase::UnsafeRepair && !s.local.empty())
        view.body += tr("\nRequired    %1 · %2")
                         .arg(QString::fromStdString(s.local), QString::fromStdString(s.build));
    body->setText(view.body);
    retry->setText(s.phase == Phase::MissingArchive || s.phase == Phase::DamagedArchive ||
                           (s.phase == Phase::UnsafeRepair && !s.lookupFailed)
                       ? tr("Retrieve")
                       : tr("Retry"));
    importButton->setVisible(s.phase == Phase::UnsafeRepair || s.phase == Phase::NoPackage);
    settings->setVisible(
        !s.runtime.empty() &&
        (s.phase == Phase::Checking || s.phase == Phase::Permission || s.phase == Phase::Invalid));
    retry->setVisible(s.retry());
    quit->setVisible(s.retry());
    play->setVisible(s.play());
    progress->setVisible(transferring);
    note->setVisible(transferring);
    if (s.retry() && last.phase != s.phase)
        retry->setFocus();
    last = s;
    body->setMinimumHeight(0);
    adjustSize();
    layout()->activate();
    // Fractional scaling can change wrapping once the final width is known.
    body->setMinimumHeight(body->heightForWidth(body->width()));
    adjustSize();
}
} // namespace sa

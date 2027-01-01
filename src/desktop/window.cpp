#include "window.hpp"
#include "presentation/view_model.hpp"
#include <QtWidgets>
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
Window::Window(Style style) {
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
void Window::reject() {
    if (send)
        send(Command::Close);
    QDialog::reject();
}
void Window::render(const Snapshot &s) {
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

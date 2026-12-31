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
        row->addWidget(quit);
    } else {
        row->addWidget(quit);
        row->addWidget(play);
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
    static_cast<StatusSymbol *>(symbol)->setState(s);
    auto view = present(s);
    title->setText(view.title);
    body->setText(view.body);
    retry->setVisible(s.retry());
    quit->setVisible(s.retry());
    play->setVisible(s.play());
    progress->hide();
    note->hide();
    if (s.phase == Phase::Download || s.phase == Phase::Streaming) {
        progress->show();
        note->show();
        progress->setRange(0, s.total ? 100 : 0);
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
    }
    if (s.retry() && last.phase != s.phase)
        retry->setFocus();
    last = s;
    adjustSize();
}
} // namespace sa

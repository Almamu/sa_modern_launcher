#include "../support/session_fixture.hpp"
#include "desktop/window.hpp"
#include "presentation/view_model.hpp"
#include <QtTest/QTest>
#include <QtWidgets>
using namespace sa;

static Candidate game(std::string tag, bool installed, bool saved, bool remote,
                      NotesStatus status = NotesStatus::Published) {
    Candidate c;
    c.release.tag = tag;
    c.release.size = 42000000;
    c.remote = remote;
    c.installed = installed;
    c.saved = saved;
    std::string body = "## Smoother driving\n- Improved camera movement when turning at speed.\n"
                       "- Reduced stutter when entering a new area.\n\n## Other fixes\n"
                       "- Fixed a crash when returning from the pause menu.\n"
                       "- Improved keyboard navigation in display settings.";
    if (tag == "v1.3.0")
        body = "## Display improvements\n- Added more widescreen resolutions.\n"
               "- Fixed a problem saving display settings.";
    if (tag == "v1.2.0")
        body = "## Improved gamepad input\n- Added support for more controllers.";
    c.notes = std::make_shared<Notes>(Notes{body, "2026-12-18T12:00:00Z", "", status});
    return c;
}

static Snapshot state(int id) {
    Snapshot s;
    auto h = std::make_shared<Home>();
    s.home = h;
    s.phase = Phase::Ready;
    s.local = "v1.3.0";
    h->managedUpdates = host() == Style::Gnome;
    s.installed = host() != Style::Windows;
    h->rows = {game("v1.4.0", false, false, true), game("v1.3.0", true, true, true),
               game("v1.2.0", false, true, true)};
    h->target = h->rows.front();
    h->published = "v1.4.0";
    switch (id) {
    case 1:
        s.phase = Phase::Checking;
        h->target = {};
        break;
    case 4:
        h->target = h->rows.back();
        h->choice.tag = "v1.2.0";
        break;
    case 12:
        h->choice.tag = "v1.1.0";
        h->target = {};
        break;
    case 25:
    case 26:
    case 27: {
        s.local = h->choice.tag = "v1.4.0";
        auto old = game(s.local, true, true, false);
        old.notes = std::make_shared<Notes>(Notes{"Improved camera movement when turning at speed.",
                                                  "2026-12-12",
                                                  {},
                                                  NotesStatus::Cached});
        old.release.digest = "sha256:8e72a61c" + std::string(56, '0');
        auto replacement = h->target;
        replacement.release.digest = "sha256:b39d170f" + std::string(56, '0');
        replacement.notes =
            std::make_shared<Notes>(Notes{"Updated build with a fix for startup crashes.",
                                          "2026-12-18",
                                          {},
                                          NotesStatus::Published});
        h->copies = {old, replacement};
        h->target = id == 26 ? old : replacement;
        if (id != 25)
            h->choice.digest = h->target.release.digest;
        break;
    }
    case 28:
        h->reset = true;
        break;
    case 34:
        s.local = "v1.4.0";
        h->target = game("v1.3.0", false, false, true);
        h->choice.tag = h->published = "v1.3.0";
        h->rows = {game(s.local, true, true, false), h->target, h->rows.back()};
        break;
    case 5:
        s.local.clear();
        break;
    case 6:
    case 32:
        h->target = game(s.local, true, true, true,
                         id == 32 ? NotesStatus::Cached : NotesStatus::Published);
        h->choice.tag = s.local;
        break;
    case 7:
    case 8:
    case 9:
        h->target.notes = std::make_shared<Notes>(Notes{{},
                                                        {},
                                                        {},
                                                        id == 7   ? NotesStatus::Loading
                                                        : id == 8 ? NotesStatus::Empty
                                                                  : NotesStatus::Failed});
        break;
    case 10:
    case 11:
    case 29:
    case 30:
    case 33:
        h->offline = true;
        h->published.clear();
        h->rows.erase(h->rows.begin());
        h->pending = id == 33;
        if (id == 11 || id == 30) {
            h->target = {};
            h->choice.tag = id == 11 ? "v1.4.0" : "v1.1.0";
            if (id == 11) {
                s.local.clear();
                h->rows.clear();
            }
        } else {
            if (id != 10)
                h->choice.tag = "v1.2.0";
            h->target = game(id == 10 ? s.local : h->choice.tag, id == 10, true, false,
                             NotesStatus::Cached);
        }
        break;
    case 17:
        s.phase = Phase::Cancelled;
        break;
    case 18:
    case 19:
    case 20:
    case 21:
        h->retryAttempt = true;
        s.phase = id == 18   ? Phase::Integrity
                  : id == 19 ? Phase::Space
                  : id == 20 ? Phase::LaunchFailed
                             : Phase::Interrupted;
        if (id == 19)
            s.detail = "120";
        if (id == 20)
            s.local = "v1.4.0";
        break;
    case 22:
        s.phase = Phase::Invalid;
        break;
    case 23:
        h->modified = true;
        s.phase = Phase::ConfirmAssets;
        break;
    case 31:
        s.phase = Phase::Closing;
        break;
    case 13:
        s.phase = Phase::Download;
        s.received = 25620000;
        s.total = 42000000;
        break;
    case 14:
        s.phase = Phase::Verifying;
        break;
    case 15:
        s.phase = Phase::Installing;
        break;
    case 16:
        s.local = "v1.4.0";
        s.phase = Phase::Starting;
        break;
    case 24:
        h->published = "v1.3.0";
        s.local = "v1.4.0";
        h->target.installed = true;
        break;
    }
    s.target = h->target.release.tag;
    return s;
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    // Inspect the actual popup, not the temporary animation overlay on Windows.
    QApplication::setEffectEnabled(Qt::UI_AnimateCombo, false);
    qInfo() << QSysInfo::prettyProductName() << app.platformName() << app.devicePixelRatio();
    const auto out = qEnvironmentVariable("SA_CAPTURE_DIR");
    CHECK(out.isEmpty() || QDir().mkpath(out));
    Window w;
    std::vector<Command> commands;
    w.send = [&](Command c) { commands.push_back(c); };
    w.render(state(1));
    w.show();
    app.processEvents();
    auto play = w.findChild<QPushButton *>("homePlay");
    auto notes = w.findChild<QTextEdit *>("homeNotes");
    auto progress = w.findChild<QProgressBar *>("homeProgress");
    auto versions = w.findChild<QComboBox *>("versions");
    auto banner = w.findChild<QLabel *>("banner");
    auto heading = w.findChild<QLabel *>("homeHeadline");
    auto detail = w.findChild<QLabel *>("homeDetail");
    auto secondary = w.findChild<QPushButton *>("homeSecondary");
    auto tool = w.findChild<QPushButton *>("notesAction");
    CHECK(play && notes && progress && versions && banner && heading && detail && secondary &&
          tool);
    CHECK(!banner->pixmap().isNull() && notes->isReadOnly());
    auto size = w.size();
    auto show = [&](int id) {
        auto s = state(id);
        w.render(s);
        app.processEvents();
        CHECK(w.size() == size);
        CHECK(play->isVisible() && versions->isVisible());
        CHECK(!play->accessibleName().isEmpty() && !versions->accessibleName().isEmpty());
        if (!out.isEmpty()) {
            QTest::qWait(35);
            CHECK(w.grab().save(out + QString("/H%1.png").arg(id, 2, 10, QChar('0'))));
        }
    };
    show(1);
    CHECK(!play->isEnabled());
    show(2);
    CHECK(play->isEnabled() && heading->text().contains("42"));
    CHECK(detail->text().contains("v1.4.0") && detail->text().contains("v1.3.0"));
    show(5);
    CHECK(detail->text().contains("install"));
    show(6);
    CHECK(heading->text().contains("Ready"));
    play->setFocus();
    for (auto id : {7, 8, 9}) {
        show(id);
        CHECK(play->isEnabled() && w.focusWidget() == play);
        CHECK(!notes->toPlainText().contains("Display improvements"));
    }
    CHECK(tool->isVisible());
    tool->click();
    CHECK(commands.back() == Command::RetryNotes);
    for (auto id : {13, 14, 15, 16}) {
        show(id);
        CHECK(!versions->isEnabled() && !play->isEnabled());
        CHECK(heading->text().contains("v1.4.0"));
        if (id == 13) {
            CHECK(progress->isVisible() && progress->value() == 61);
            auto streaming = state(id);
            streaming.total = 0;
            secondary->setFocus();
            w.render(streaming);
            CHECK(w.focusWidget() == secondary && progress->maximum() == 0);
        }
    }
    show(24);
    CHECK(versions->currentText().contains("v1.4.0"));
    CHECK(heading->text().contains("newer") && detail->text().contains("v1.3.0") &&
          detail->text().contains("v1.4.0"));
    show(32);
    CHECK(notes->toPlainText().contains("Cached"));
    std::vector<Choice> choices;
    w.choose = [&](Choice c) { choices.push_back(c); };
    w.render(state(2));
    CHECK(versions->count() == 4 && versions->currentIndex() == 0);
    versions->setFocus();
    QTest::qWait(100);
    QTest::keyPress(versions, Qt::Key_Down, Qt::AltModifier);
    // Synthetic input has no compositor seat serial. Inspect the Qt popup synchronously
    // before native focus notifications can dismiss it on headless desktops.
    auto popup = versions->view();
    CHECK(popup->isVisible() || QTest::qWaitFor([&] { return popup->isVisible(); }, 1000));
    if (!out.isEmpty()) {
        auto image = w.grab();
        auto menu = popup->window();
        QPainter painter(&image);
        const auto pos = versions->mapTo(&w, QPoint(0, -menu->height()));
        painter.drawPixmap(pos, menu->grab());
        painter.end();
        CHECK(image.save(out + "/H03.png"));
    }
    QTest::keyClick(popup, Qt::Key_Down);
    QTest::keyClick(popup, Qt::Key_Escape);
    QTest::keyRelease(versions, Qt::Key_Down, Qt::AltModifier);
    CHECK(choices.empty() && versions->currentIndex() == 0);
    versions->showPopup();
    QTest::keyClick(popup, Qt::Key_End);
    QTest::keyClick(popup, Qt::Key_Return);
    CHECK(choices.size() == 1 && choices.back().tag == "v1.2.0");
    show(4);
    CHECK(play->isEnabled() && heading->text().contains("older"));
    CHECK(detail->text().contains("v1.3.0") && detail->text().contains("v1.2.0"));
    show(12);
    CHECK(!play->isEnabled() && versions->currentText().contains("v1.1.0"));
    for (int i = 0; i < 20; ++i) {
        QElapsedTimer timer;
        timer.start();
        auto item = state(i % 2 ? 32 : 4);
        w.render(item);
        app.processEvents();
        CHECK(notes->toPlainText().contains(QString::fromStdString(item.target)));
        CHECK(notes->toPlainText().contains(i % 2 ? "Display improvements" : "Improved gamepad"));
        CHECK(timer.elapsed() < 1000);
    }
    show(25);
    CHECK(!play->isEnabled());
    auto copy = w.findChild<QPushButton *>("copy0");
    CHECK(copy && copy->text().contains("8e72a61c"));
    copy->click();
    CHECK(choices.back() == state(26).home->choice);
    show(26);
    CHECK(play->isEnabled() && notes->toPlainText().contains("Cached"));
    w.findChild<QPushButton *>("copy1")->click();
    CHECK(choices.back() == state(27).home->choice);
    show(27);
    CHECK(play->isEnabled() && detail->text().contains("42"));
    CHECK(!notes->toPlainText().contains("Cached"));
    show(28);
    CHECK(play->isEnabled() && heading->text().contains("reset"));
    show(34);
    CHECK(versions->currentText().contains("Download"));
    CHECK(heading->text().contains("v1.4.0") && heading->text().contains("v1.3.0"));
    CHECK(detail->text().contains("42"));
    show(10);
    CHECK(versions->currentText().contains("v1.3.0"));
    CHECK(play->isEnabled() && play->text().contains("offline"));
    play->click();
    CHECK(commands.back() == Command::PlayOffline);
    show(11);
    CHECK(!play->isEnabled() && tool->isVisible());
    tool->click();
    CHECK(commands.back() == Command::Import);
    secondary->click();
    CHECK(commands.back() == Command::Refresh);
    show(17);
    CHECK(play->isEnabled() && detail->text().contains("v1.3.0"));
    for (auto id : {18, 19, 20, 21}) {
        show(id);
        CHECK(!play->isEnabled() && secondary->isVisible());
        CHECK(heading->text().contains("v1.4.0"));
        if (id == 19)
            CHECK(detail->text().contains("120"));
        secondary->click();
        CHECK(commands.back() == Command::RetryAttempt);
    }
    show(22);
    CHECK(!play->isEnabled());
    secondary->click();
    CHECK(commands.back() == Command::Settings);
    show(23);
    CHECK(play->text() == "Continue");
    play->click();
    CHECK(commands.back() == Command::Continue);
    show(29);
    CHECK(heading->text().contains("v1.2.0") && heading->text().contains("v1.3.0"));
    CHECK(detail->text().contains("Offline") && play->text().contains("offline"));
    auto error = state(29);
    error.phase = Phase::Integrity;
    w.render(error);
    CHECK(!play->isEnabled() && heading->text().contains("failed"));
    CHECK(detail->text().contains("Offline") && detail->text().contains("v1.3.0"));
    show(30);
    CHECK(!play->isEnabled() && tool->isVisible() && versions->isEnabled());
    show(31);
    CHECK(!play->isEnabled() && !versions->isEnabled() && !secondary->isVisible());
    show(33);
    CHECK(!play->isEnabled() && versions->isEnabled() && heading->text().contains("Checking"));
    auto empty = state(12);
    empty.home = std::make_shared<Home>();
    w.render(empty);
    CHECK(!play->isEnabled() && !notes->toPlainText().contains("v1."));
    CHECK(!heading->text().isEmpty());
    auto changed = state(27);
    changed.phase = Phase::Changed;
    w.render(changed);
    CHECK(!play->isEnabled() && !notes->toPlainText().contains("startup crashes"));
    CHECK(secondary->isVisible());
    secondary->click();
    CHECK(commands.back() == Command::Refresh);
    auto hostile = state(2);
    auto h = std::make_shared<Home>(*hostile.home);
    hostile.home = h;
    std::string content = "<img src='https://invalid.example/image'>\n"
                          "![alt](file:///invalid)\n<script>alert(1)</script>\n";
    for (int i = 0; i < 100; ++i)
        content += "## Heading\n- A line\n";
    h->target.notes = std::make_shared<Notes>(Notes{content, {}, {}, NotesStatus::Published});
    w.render(hostile);
    app.processEvents();
    CHECK(notes->toPlainText().contains("<img") && notes->verticalScrollBar()->maximum() > 0);
    for (auto block = notes->document()->begin(); block.isValid(); block = block.next())
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            auto format = it.fragment().charFormat();
            CHECK(!format.isImageFormat() && !format.isAnchor());
        }
    CHECK(w.size() == size && play->isVisible());
    play->click();
    CHECK(commands.back() == Command::Play);
    w.render(state(13));
    CHECK(w.focusWidget() == secondary);
    w.render(state(17));
    CHECK(w.focusWidget() == play);
    w.resize(430, w.height());
    for (auto id : {2, 9, 13, 19, 25, 30, 34}) {
        w.render(state(id));
        app.processEvents();
        for (auto control : {static_cast<QWidget *>(play), static_cast<QWidget *>(versions)}) {
            CHECK(control->isVisible());
            CHECK(w.rect().contains(QRect(control->mapTo(&w, QPoint()), control->size())));
        }
    }
    w.render(state(2));
    app.processEvents();
    auto settings = w.findChild<QPushButton *>("homeSettings");
    CHECK(settings && settings->isEnabled());
    settings->setFocus();
    QSet<QWidget *> reached;
    for (int i = 0; i < 12; ++i) {
        auto focus = w.focusWidget();
        CHECK(focus);
        reached.insert(focus);
        QTest::keyClick(focus, Qt::Key_Tab);
    }
    CHECK(reached.contains(settings) && reached.contains(versions) && reached.contains(play) &&
          reached.contains(notes));
    QTest::keyClick(settings, Qt::Key_Space);
    CHECK(commands.back() == Command::Settings);
}

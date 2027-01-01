#pragma once
#include "core/events.hpp"
#include <QString>
#include <vector>
namespace sa {
struct View {
    QString title, body;
};
View present(const Snapshot &);

struct HomeRow {
    Choice choice;
    QString label, availability;
    bool selected = false;
    bool operator==(const HomeRow &) const = default;
};
struct HomeAction {
    Command command = Command::Close;
    QString text;
    bool enabled = true;
};
struct NoteBlock {
    enum Kind { Paragraph, Heading, Item } kind;
    QString text;
    bool operator==(const NoteBlock &) const = default;
};
struct HomeView {
    enum Severity { Normal, Warning, Error } severity = Normal;
    QString installation, version, date, game, headline, detail;
    std::vector<HomeRow> versions, copies;
    std::vector<NoteBlock> notes;
    HomeAction primary, secondary, notesAction;
    bool settings = true, selectable = true;
    // No value hides the bar. A negative value denotes indeterminate progress.
    std::optional<int> percent;
};
HomeView presentHome(const Snapshot &);
} // namespace sa

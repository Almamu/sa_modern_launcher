# Home interaction contract

[UI revision 01](../ui/review.html?state=2) and its [acceptance matrix](../spec.md#visual-review--revision-01) govern the existing shell. [Revision 02](../spec.md#visual-review--revision-02) covers approved states 24–34. This document describes the interactions behind the guides. The review controls and sample data never ship.

## Inputs and outputs

| User or system event | Required behavior |
| --- | --- |
| Setup complete, settings saved or dismissed, import completed, refresh requested | Invalidate outstanding browse results. Rebuild context and inventory as needed. Show Checking (01). No preparation or launch authorization. |
| Open, highlight, Escape or dismiss menu (03) | Preview focus only. Restore committed selection on dismissal. Do not persist a highlighted or programmatically selected row. |
| Commit Latest or a tag (02, 04–06, 12) | Persist policy, resolve against current context and render the selected tag, installed tag, availability, notes and action state together. Keep the prior selection on persistence failure. |
| Notes pending, empty or failed (07–09) | Clear obsolete text. Keep a known playable target usable. Retry notes only for the current identity. |
| Lookup failed (10–11) | Explain unknown currency. Offer Play offline only with a verified target. Retry updates metadata. Import opens existing archive management. |
| Play or Play offline | Accept one enabled action for the displayed selection revision. Freeze target before work. Ignore auto-repeat and duplicate input. |
| Progress (13–16) | Lock selector, settings, import and competing Play. Display the fixed tag and current operation. Use determinate progress only for known positive totals. Retain safe Cancel during download and verification. |
| Cancel or close (17) | Stop accepting events and revoke any unclaimed launch. Cancel clears all retry intent and returns home after cleanup. Closing cannot spawn a new child. Never terminate an already launched game. |
| Verification, space, startup or transfer failure (18–21) | Show affected tag, actionable cause, actual installed state and known shortfall. Explicit Retry on an attempt error creates a new single-use attempt for the same visible target. Resume download or installation from the last verified safe point, then launch once. Retry a child-start failure by revalidating and starting the installed copy without reinstalling. If identity or availability changed, return to review and require Play. |
| Missing data or modified assets (22–23) | Settings permits correction. Continue acknowledges the existing asset warning for this attempt only. Never bypass runtime verification. |

Retry on a lookup, notes, settings or import problem is read-only. A recovery dialog, background completion or reconnection cannot grant Play. Existing conflict and rollback dialogs remain in force.

## Ownership and ordering

- The desktop sends typed intents with a stable choice ID, independent of translated labels and row indices. The presenter returns structured rows, status, phase, progress, notes blocks, accessible names and enabled actions. Widgets do not compare versions or infer consent from button text.
- The runtime issues context, catalog, selection and attempt identifiers. Drop stale results before rendering or writing selected notes. Each active attempt accepts strictly increasing sequences. A new request has its own cancellation and launch claim. Never reset a shared stop flag while an old worker can still publish.
- Allow selection while notes load. Replace the displayed text and reset only its scroll position on a committed selection. Keep the action strip visible, preserve focus through progress and reserve space for changing status text. Restore focus to the initiating control on return.
- Keep the approved caption and native shortcuts, including Windows Alt+Down, macOS Command-comma and GNOME header actions. The dropdown is keyboard operable and Escape dismisses it without mutation. Use text labels for availability and progress in addition to styling. Use the existing banner and native system colors.

## Recovery and combined states

- A retry must match the captured policy, tag, build, archive revision, source, options and offline consent context. Discard intent on cancellation, changed identity or changed context. Only an explicit operation Retry can renew authorization. Metadata-only retry never starts a game.
- Closing during check, download or verification requests cancellation and safe cleanup. While applying changes, defer exit until commit or rollback completes. Suppress further launches. Before the irreversible child-start claim, cancellation wins. After handoff, exit without terminating the child.
- Apply FR-016 in descending priority. Use the first applicable message as the headline and keep other material warnings visible below it. Clear resolved failures before showing progress. Keep notes failures in the notes pane. A disabled action stays disabled even when an informational message is present.
- Present one dropdown entry per tag. In a republication conflict show the copy choices inside the notes area. The choice applies to this resolved identity during the session. Reopening or a further replacement requires renewed selection when multiple revisions remain. Never silently collapse an unresolved conflict to a single candidate.

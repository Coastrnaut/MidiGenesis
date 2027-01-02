#pragma once
// Layered piano roll raster backend (MG-407). Executes the Qt-free mg::roll::DrawList with QPainter.
//
// One paint routine, many targets: paintDrawList() depends only on QPainter, so the raster widget below, offscreen
// QImage/QPicture targets and an optional accelerated widget all draw the same list (Qt 2D painting example, S422).
// Accelerated hook (NOT implemented, no GPU claim): a QOpenGLWidget subclass whose paintGL() opens a QPainter on
// itself and calls paintDrawList() with the same list (S421). The scene owns no GPU resources, so a context loss
// needs no scene rebuild; the raster widget remains the always-available fallback (remote desktop, no driver).
// The legacy single-track PianoRollWidget (editors.cpp) is unchanged; the scene can represent its view.
#include <QImage>
#include <QWidget>
#include <QStringList>
#include <functional>
#include <memory>
#include <optional>

#include "midigenesis/core/time.h"
#include "midigenesis/pianoroll/authorship.h"
#include "midigenesis/pianoroll/backend_select.h"
#include "midigenesis/pianoroll/clipboard.h"
#include "midigenesis/pianoroll/scoped_undo.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/drums.h"
#include "midigenesis/pianoroll/expression.h"
#include "midigenesis/pianoroll/finding_pair.h"
#include "midigenesis/pianoroll/gesture.h"
#include "midigenesis/pianoroll/guides.h"
#include "midigenesis/pianoroll/layers.h"
#include "midigenesis/pianoroll/navigation.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/pianoroll/playhead.h"
#include "midigenesis/pianoroll/proposal.h"
#include "midigenesis/pianoroll/render_cache.h"
#include "midigenesis/pianoroll/snap.h"
#include "midigenesis/pianoroll/sound_cues.h"
#include "midigenesis/pianoroll/velocity.h"
#include "pianoroll_accessible.h"
#include "pixel_fill.h"

class QPainter;
class QListWidget;
class QMenu;
class QTimer;

namespace mg::gui {

class QPainterRollBackend : public mg::roll::RenderBackend {
public:
    // `tee`, when given, receives every call too (used by tests to compare with the recording oracle).
    // MG-3081: `pixels`, when given, is the picture `painter` is open on, untransformed.
    explicit QPainterRollBackend(QPainter& painter, mg::roll::RenderBackend* tee = nullptr, PixelTarget* pixels = nullptr);
    void begin(int width, int height) override;
    void rects(mg::roll::DrawLayer layer, const mg::roll::DrawStyle& style, std::span<const mg::roll::RectCmd> cmds) override;
    void lines(mg::roll::DrawLayer layer, const mg::roll::DrawStyle& style, std::span<const mg::roll::LineCmd> cmds) override;
    void texts(mg::roll::DrawLayer layer, const mg::roll::DrawStyle& style, std::span<const mg::roll::TextCmd> cmds) override;
    void end() override;

private:
    QPainter& p_;
    mg::roll::RenderBackend* tee_;
    int clipW_ = 0, clipH_ = 0;  // MG-551 follow-up: the clip set by begin()
    PixelTarget* pixels_;  // MG-3081: the picture the painter is open on; its notes are filled there directly
};

// Executes `list` on any QPaintDevice the painter is open on (widget, QImage, QPicture, QOpenGLWidget).
void paintDrawList(QPainter& painter, const mg::roll::DrawList& list, mg::roll::RenderBackend* tee = nullptr);
// MG-3081: the same picture on the painter of a widget. Everything below the first text is drawn into `frame` (kept by the
// widget between frames) and copied, which is far cheaper for a song of many thousand notes.
void paintDrawListFramed(QPainter& painter, const mg::roll::DrawList& list, QImage& frame);
// MG-429 T012: the pixels an aliased QPainter::drawLine of pen `width` covers on the raster engine for a horizontal or
// vertical line (both endpoints included); nullopt for a diagonal line. The backend fills this rectangle instead of
// stroking, so the raster and OpenGL paint engines produce the same pixels.
std::optional<QRect> axisLineRect(const mg::roll::LineCmd& c, int width);

// Raster (software) layered roll view. MG-413: forwards pointer and key input to the Qt-free RollGesture and hands each
// completed gesture's NoteEdit to an EditSink (LayeredRollEditor today; the workspace service later, MG-327). It never
// changes the song itself and writes nothing while the pointer moves.
// Tie rule (MG-2558): the pointer's logical position is floored to its logical pixel (at any display scale), note
// rectangles are half-open [x, x + w), and later items are tested first (MG-407), so the exact boundary pixel of two
// adjacent notes belongs to the later note.
class LayeredRollWidget : public QWidget {
    Q_OBJECT
public:
    explicit LayeredRollWidget(QWidget* parent = nullptr);
    // `whole` (MG-1562): the scene of the whole song when `scene` holds only isolated bars; proposals compare with it.
    // `keepDrag` (MG-2432, here and in the two calls below): a held note drag goes on. Only for a refresh after which the
    // same tracks can be edited, with the same notes at the same places; every other refresh ends the drag (MG-421).
    void setScene(std::shared_ptr<const mg::roll::Scene> scene, const mg::TimeMap* timeMap = nullptr,
                  std::shared_ptr<const mg::roll::Scene> whole = nullptr, bool keepDrag = false);
    // MG-423 companion views (velocity lane): the current scene and theme, and the single edit path. submitEdit hands a
    // NoteEdit made elsewhere to the same handling as a roll gesture (EditSink -> one undo step; status and signals).
    std::shared_ptr<const mg::roll::Scene> scene() const { return scene_; }
    const mg::roll::RenderTheme& theme() const { return theme_; }
    void submitEdit(const mg::roll::NoteEdit& edit);
    // MG-424: expression lane edits through the same sink (one undo step), song and time map for the lanes.
    void submitExpression(const mg::roll::ExpressionEdit& edit);
    // MG-425 scale and chord guides (view state; the roll starts with both off). K toggles the scale guide, J the
    // chord guide. Guides never change notes; with both off the draw list is unchanged.
    void setGuideSettings(const mg::roll::GuideSettings& s);
    const mg::roll::GuideSettings& guideSettings() const { return guides_; }
    QString guideText() const;  // describeGuides at the note cursor (or the view's left edge)
    const mg::Composition* song() const { return song_; }
    const mg::TimeMap* timeMap() const { return timeMap_; }
    void setLayerOrder(const mg::roll::LayerOrder& order);
    void setViewport(const mg::roll::Viewport& vp);
    void setTheme(const mg::roll::RenderTheme& theme);
    // MG-411: the view consumes the MG-409 layer model (render order: visibility, order, active) and the MG-410 palette
    // theme. Neither call changes the song or persists anything.
    void setLayerModel(const mg::roll::TrackLayerModel& model, bool keepDrag = false);
    void setTrackPalette(const mg::roll::TrackPalette& palette, mg::roll::Theme theme,
                         const mg::roll::TrackLayerModel* layers = nullptr);
    // MG-1558: the system high-contrast pairs, applied after the token theme of every later setTrackPalette call
    // (std::nullopt: token colours only). Display only.
    void setSystemContrast(const std::optional<mg::roll::SystemContrastPairs>& pairs);
    const std::optional<mg::roll::SystemContrastPairs>& systemContrast() const { return systemContrast_; }
    const mg::roll::LayerOrder& layerOrder() const { return order_; }
    const mg::roll::Viewport& viewport() const { return vp_; }
    mg::roll::DrawList currentDrawList() const;  // what the next paint will execute
    QSize sizeHint() const override { return {900, 400}; }

    // MG-413 editing.
    void setEditSink(mg::roll::EditSink* sink) { sink_ = sink; }
    void setEditScope(const mg::roll::EditScope& scope, bool keepDrag = false);  // updates the gesture scope and the mode text
    mg::roll::RollGesture& gesture() { return gesture_; }
    const mg::roll::RollGesture& gesture() const { return gesture_; }
    // e.g. "Focus mode: editing track 6 only; other tracks are context." plus the MG-426 lane mode and channel notice.
    QString modeText() const;
    QString statusText() const { return statusText_; }  // last refusal or applied edit
    // MG-414: scope description shown as a banner (multi-track mode) and in the accessible description.
    void setScopeDescription(const QString& text);
    QString scopeDescription() const { return scopeText_; }
    // MG-415: overlap pick list ("Overlapping notes"); visible only while the gesture has an open list.
    QListWidget* pickListWidget() const { return pickList_; }
    // MG-417 grid and snap (view state). The widget starts with snapping OFF (division 1/16) so existing editing is
    // unchanged until the host enables it; Alt held during a gesture inverts snapping for that gesture. With snapping
    // on, division lines are drawn and Left/Right nudge by one grid position.
    void setSnapSettings(const mg::roll::SnapSettings& s);
    const mg::roll::SnapSettings& snapSettings() const { return snap_; }
    QString gridText() const;  // "Grid 1/16, snap on" / "Grid 1/8 triplet, snap off"
    // MG-417 quantize preview overlay (read-only): dashed outlines at the previewed positions plus the summary in the
    // accessible description. Cleared by clearQuantizePreview() and by any scene change.
    // MG-1566: `reasons` (one line per moving note) are listed beside the notes while the preview is shown; Enter then
    // applies it and Escape drops it (quantizeApplyRequested, quantizeCancelRequested).
    void setQuantizePreview(const std::vector<mg::roll::QuantizeChange>& changes, const QString& summary, const QStringList& reasons = {});
    void clearQuantizePreview();
    const std::vector<mg::roll::QuantizeChange>& quantizePreviewChanges() const { return quantizePreview_; }
    // MG-418 zoom and pan. Wheel: plain = vertical scroll, Shift = horizontal scroll, Ctrl = time zoom at the pointer,
    // Alt = row zoom at the pointer (accumulated angle deltas). Keys: Ctrl+= / Ctrl+- time zoom, Ctrl+Shift+= /
    // Ctrl+Shift+- row zoom (anchored at the pointer when it is over the roll, else the centre), Page Up/Down one
    // octave, Ctrl+Page Up/Down one view width, Z fit selection (song when nothing is selected), X fit song. Pointer
    // positions are floored to logical pixels at any display scale. View state only.
    void zoomTime(int steps, std::int64_t anchorX);
    void zoomRows(int steps, std::int64_t anchorY);
    void panView(std::int64_t dx, std::int64_t dy);
    QString zoomText() const;
    // MG-419 selection tools: lasso (drag on empty space; Shift adds, Ctrl toggles), Alt-drag time range, Shift-click
    // adds; keys Ctrl+arrows (note cursor, Shift extends), Ctrl+Space (toggle), Ctrl+Shift+Home/End (extend to first/
    // last), Escape (clear when no gesture is active). The selection count is always drawn (bottom-left) and is in the
    // accessible description and the status text.
    QString selectionText() const;
    void adoptSelection(const std::vector<StableId>& ids);  // replace by IDs (other views); emits selectionChanged
    // MG-420 draw tool: B toggles; in draw mode a click on empty space adds a note to the draw track (the active
    // track) through the edit sink when released; dragging sets the length; Escape / focus loss cancel; Ctrl+Enter
    // adds a note after the note cursor. The tool is shown in the mode text.
    void setTool(mg::roll::RollTool tool);
    mg::roll::RollTool tool() const { return gesture_.tool(); }
    void setDrawTrack(StableId trackId);
    // MG-422 copy, paste and duplicate. The song is read (never written) for copying and placement; edits go through
    // the edit sink as ONE Create edit each (one undo step). Ctrl+C copies the selection; Ctrl+V pastes with the
    // current mapping (default: same tracks) at the bar under the pointer, else after the previous paste (or after
    // the copied group); Ctrl+Shift+V pastes into the active track; Ctrl+D duplicates into the bar after the selection.
    // The new notes become the selection. The clipboard is an in-memory snapshot (never persisted, not the system
    // clipboard).
    void setSong(const mg::Composition* song) { song_ = song; }
    // MG-2218: N / Shift+N move the listening position of the active track one step (a grid step, else a beat). It stops on
    // rests and locked places too, says the place and emits placeReached. The selection and the song stay as they are.
    void stepListening(int direction);
    std::optional<mg::Tick> listeningPosition() const { return listenAt_; }
    QString placeText() const { return placeText_; }  // "" until a move, and after the song changed
    // MG-1567: who wrote each note (person, model or unknown), folded from the song's version history by the editor.
    // Note labels get a text mark ("AI", "?"), note descriptions say who wrote the note, and the roll's tooltip and
    // description state the active track's counts. View state only; never written.
    void setNoteAuthorship(mg::roll::NoteAuthorship authorship);
    const mg::roll::NoteAuthorship& noteAuthorship() const { return authorship_; }
    QString authorshipText() const;  // active track line, or the no-history line; "" before any authorship is set
    bool hasAuthorship() const { return authorshipSet_; }
    const mg::roll::NoteClipboard& clipboard() const { return clipboard_; }
    void setPasteMapping(const mg::roll::TrackMapping& mapping);
    const mg::roll::TrackMapping& pasteMapping() const { return mapping_; }
    // MG-4303: the private marks that hold for the shown song now; notes copied from a private place stay private where they are pasted.
    // `songNumber`: another number for every song that is opened, 0: not known. Only the same number says for certain that notes go back into their own song.
    void setPresentPrivateMarks(std::function<mg::PrivateMarks()> marks, std::function<std::uint64_t()> songNumber) {
        presentMarks_ = std::move(marks);
        songNumber_ = std::move(songNumber);
    }
    bool copySelection();
    bool pasteAtBar(int bar);                                       // with pasteMapping()
    bool pasteAtBar(int bar, const mg::roll::TrackMapping& mapping);
    bool duplicateSelection();
    int nextPasteBar() const;
    // MG-3777: how a paste lands (merge, replace, insert); view state, merge by default and after another song is opened.
    void setPasteMode(mg::roll::PasteMode mode);
    // MG-1576: the scope of Ctrl+Alt+Z - the active track, limited to the bars spanned by its selected notes when some
    // are selected (1-based, inclusive).
    mg::roll::UndoScope scopedUndoScope() const;
    mg::roll::PasteMode pasteMode() const { return pasteMode_; }
    // MG-1565: voice-leading findings listed below the roll (hidden while empty). Enter on a row (or selectFinding)
    // resolves the finding against the current song and selects its two notes, the note cursor on the first voice's.
    // MG-1564: the first note's track becomes the active one and the view goes to its bar; a second note that cannot be
    // edited there is not selected and named in the status text. listVoiceFindings(true) checks the tracks shown and lists
    // what it finds, false hides the list.
    void listVoiceFindings(bool on);
    void setVoiceFindings(const std::vector<mg::theory::Finding>& findings);
    QListWidget* voiceFindingsList() const { return findingsList_; }
    bool selectFinding(int row);
    // MG-1565: the note menu of the note under the cursor (Shift+F10, the Menu key, a keyboard context-menu event), at
    // that note; closing it returns focus to the roll with the same cursor note. False (status) without a cursor note.
    bool openNoteMenu();
    QMenu* noteMenu() const { return noteMenu_; }

    // MG-426 drum lanes (view state; never written to the song). The active track's channel decides: channel 10 shows
    // drum lanes (GM percussion names) in an attached keyboard strip and drum names in percussion note labels; other
    // channels keep piano keys (a drums-role track off channel 10 gets a notice). Ctrl+Shift+D toggles pitch view.
    mg::roll::LanePresentation lanePresentation() const;
    // MG-427 read-only proposal preview: added/removed/changed notes drawn over the roll (track colours with pattern,
    // outline and badge cues; never hit targets), the summary and change lines in the accessible description. The
    // preview is bound to the content fingerprint of the scene it was computed from: setProposalPreview refuses a diff
    // whose base differs from the shown scene, and setScene drops a preview whose base no longer matches (notice
    // "Proposal preview removed: ..."). Nothing here edits the song; accepting is the host's approval path.
    bool setProposalPreview(const mg::roll::ProposalDiff& diff, const QStringList& lines);
    void clearProposalPreview();
    bool hasProposalPreview() const { return proposal_.has_value(); }
    const mg::roll::ProposalDiff* proposalPreview() const { return proposal_ ? &*proposal_ : nullptr; }
    QStringList proposalLines() const { return proposalLines_; }
    QString proposalNotice() const { return proposalNotice_; }
    std::uint64_t sceneFingerprint() const;  // MG-551 follow-up: computed on first use after a song change
    // MG-428 playhead, follow, loop band and seek (view state; the MG-512 transport owns position and loop, see
    // RollTransportBridge). setPlayhead is display-only at any rate: it may page the view (follow) and repaints, and
    // never touches the gesture, the edit sink or the song. A manual horizontal scroll/zoom/page/fit while playing
    // suspends follow; F resumes (or toggles it off/on), a seek or a new playback start resumes it. L asks the
    // transport to loop the time range or the selection's time span, Shift+L clears the loop, G seeks to the note cursor (or the
    // view's left edge), Shift+double-click seeks to the pointer (snapped when snapping is on).
    void setPlayhead(const mg::roll::PlayheadView& p);
    const mg::roll::PlayheadView& playhead() const { return playhead_; }
    mg::roll::FollowController& followController() { return follow_; }
    QString playheadText() const;
    // MG-2211: true while the view moves because it follows the playhead (viewportChanged is emitted then too).
    bool followScrolling() const { return followScrolling_; }
    void manualHorizontalNavigation();  // MG-428: suspends follow while playing
    void setPlaybackStatus(const QString& text);  // transport refusals ("Nothing to play.") shown in the status text
    // MG-429 render path. Software (raster QPainter) is the default and the fallback; the optional accelerated path is a
    // child OpenGL surface painting the same draw list, chosen by decideBackend(preference, probe). The preference
    // starts Off (environment MIDIGENESIS_ROLL_RENDER=off|auto|on overrides it at construction). `injected` replaces the
    // real probe (tests). A context failure or loss falls back to software for the rest of the session (view,
    // selection, gesture and overlays are untouched because they live in this widget, not in the surface).
    void setRenderPreference(mg::roll::RenderPreference pref, const mg::roll::RenderProbe* injected = nullptr);
    mg::roll::RenderPreference renderPreference() const { return renderPref_; }
    const mg::roll::BackendDecision& renderDecision() const { return decision_; }
    QString renderPathText() const { return QString::fromStdString(decision_.text); }
    bool isAccelerated() const { return glSurface_ != nullptr; }
    int paintedFrames() const { return paintedFrames_; }  // MG-2329: frames this widget drew in software
    QWidget* renderSurface() const { return glSurface_; }
    const mg::roll::GridCache& gridCache() const { return gridCache_; }  // MG-430 (hits/misses for diagnostics)
    void simulateContextLossForTest();
    // MG-549 render fallback. While the decision is accelerated, a 2 s timer calls recheckRenderEnvironment(): when the
    // session has become remote (SM_REMOTESESSION or a RemoteFX session, gui::isRemoteSessionNow()) the decision is
    // recomputed and the roll draws in software. Every accelerated -> software transition emits renderFallback(text)
    // once; the roll never switches back by itself. Test hooks: an injected remote-session reader, and no GL surface
    // (decision logic without a real context - simulated).
    void recheckRenderEnvironment();
    void setRemoteSessionReaderForTest(std::function<bool()> reader);
    void setGlSurfaceEnabledForTest(bool enabled) { glSurfaceEnabled_ = enabled; }
    void setPitchView(bool on);
    bool pitchView() const { return pitchView_; }

    // MG-530 custom piano accessibility: the notes in view as accessible items of the roll (see pianoroll_accessible.h).
    // accessState() returns the current list, item texts and summary (rebuilt lazily without events when stale).
    RollAccessState& accessState() const;
    const mg::roll::AccessibleNoteList& accessibleNoteList() const { return accessState().list; }
    QString accessibleSummary() const { return accessState().summary; }
    // MG-530: Alt+Down / Alt+Up make the next / previous visible, editable track active (song order, wrapping). In
    // focus mode the edit scope follows; the draw track follows. View state only; emits activeTrackChanged.
    void switchActiveTrack(int step);
    void activateTrack(StableId next);  // MG-1564: also for a finding's track
    // MG-2161: the active track is about to become `next`. A gesture that still holds the button is given up (no edit,
    // the selection from before the press returns) and refused with a message naming both tracks, read from `song`.
    // Returns true when a gesture was refused; does nothing when `next` is already active or no gesture is held.
    bool refuseGestureForTrackChange(const mg::Composition* song, StableId next);

    // MG-1562 isolation, in words (empty: nothing is isolated). The editor decides what is isolated and hands over the
    // layers and the scene to show; this is only what the view says about it. I, Shift+I and Escape ask the editor.
    void setIsolation(const QString& text);
    bool isolated() const { return !isolationText_.isEmpty(); }
    QString isolationText() const { return isolationText_; }
    void showRefusal(const mg::Error& e);  // status text and editRefused
    void showStatus(const QString& text);

    // MG-1503 folded drum view (view state): only the rows with a note in a visible drum track, and rows added by hand.
    // It acts while the active track shows drum lanes; scroll position and row height return when it ends.
    void setDrumFold(bool on);
    bool drumFold() const { return drumFold_; }
    void showDrumRow(int pitch);  // adds a row (and folds) and brings it into view
    // The view with all rows, also while the rows are folded: what a window session stores and restores.
    mg::roll::Viewport unfoldedViewport() const;
    void restoreUnfoldedViewport(const mg::roll::Viewport& vp);
    // MG-1560 time range of the gesture in words, "" without one.
    QString timeRangeText() const;
    // MG-1560 hearing a note while it is dragged to another key; off at the start. The output must outlive this widget or
    // be detached first (setAuditionOutput(nullptr)).
    void setAuditionOutput(mg::roll::AuditionOutput* out) { audition_.setOutput(out); }
    mg::roll::AuditionOutput* auditionOutput() const { return audition_.output(); }  // MG-4489
    void setHearMoves(bool on);
    bool hearMoves() const { return hearMoves_; }
    void setKeepDragDirection(bool on);  // MG-1564: RollGesture::setFirstAxisLock, off at first and never stored
    QString lockedStopText() const;      // MG-1564: "<note> (locked, read only)" while the note cursor is on a locked note
    // MG-1566: every selected note gets this velocity (1..127), one undo step.
    void setSelectionVelocity(int velocity);
    // MG-1574: the editor says whether the wider edit scope is on at the moment.
    void setWideScope(bool on);
    bool wideScope() const { return wideScope_; }
    void forgetSong();  // another song was opened: earlier views, selections, added rows and the time range go

public slots:
    void extendTimeRange(int steps);  // MG-1560: Ctrl+Alt+Shift+Right / Left
    void backOneZoomStep();           // MG-1566: U
    void selectEarlier();             // MG-1575: Shift+U
    void fitSelection();  // MG-418: Z
    void fitSong();       // MG-418: X
    // MG-2495: the MG-421 keyboard resize as a call (one edit; the start or the end edge, in grid steps, or beats without
    // snapping). Refusals are shown like those of the keys.
    void resizeSelection(bool endEdge, int steps);

signals:
    // MG-416: the viewport (scroll, zoom, size) changed; companion views (piano keyboard) re-read viewport().
    void viewportChanged();
    void activeTrackChanged(StableId trackId);  // MG-530: Alt+Up/Down changed the active track
    void lanePresentationChanged();
    void seekRequested(mg::Tick tick);             // MG-428
    void loopRequested(mg::roll::TickRange range); // MG-428
    void loopClearRequested();                     // MG-428
    void renderFallback(const QString& text);      // MG-549: accelerated -> software, once per transition
    void renderPathChanged();                      // MG-429  // MG-426: active track, its channel or the pitch-view choice changed
    void editRefused(const QString& code, const QString& message);
    void editApplied(const QString& label);
    void selectionChanged();
    // MG-4079: the person selected notes here, also when they were selected already. Follows selectionChanged; that one also
    // comes when notes drop out of the selection by themselves.
    void selectionChosen();
    void placeReached(const mg::roll::Place& place);  // MG-2218: the listening position or the note cursor moved
    void sceneChanged();  // MG-423: emitted after setScene (song change)
    void isolateTracksRequested();  // MG-1562
    void isolateBarsRequested();    // MG-1562
    void scopedUndoRequested();     // MG-1576: Ctrl+Alt+Z; the editor reads scopedUndoScope()
    void isolationEndRequested();   // MG-1562
    void isolationChanged();        // MG-1562
    void snapSettingsChanged();                // MG-1566
    void quantizeRequested(int swingPercent);  // MG-1560: the selection, inside the time range; 0 = straight
    void quantizeApplyRequested();             // MG-1566
    void quantizeCancelRequested();            // MG-1566
    void wideScopeRequested(bool down);        // MG-1574: the button went down or up
    void wideScopeEndRequested();              // MG-1574: Escape
    void wideScopeChanged();                   // MG-1574
    void drumFoldChanged();                    // MG-1503
    void voiceFindingsShown(bool on);          // MG-1564: the findings list came or went
    void scopeConfirmationRequested();                       // Enter pressed (MG-414)
    void scopeConfirmationRequired(const QString& message);  // a bulk edit was refused as unconfirmed

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseDoubleClickEvent(QMouseEvent* e) override;  // MG-428: Shift+double-click seeks
    void wheelEvent(QWheelEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void focusOutEvent(QFocusEvent* e) override;
    void contextMenuEvent(QContextMenuEvent* e) override;  // MG-1565: keyboard reason opens the note menu
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    std::shared_ptr<const mg::roll::Scene> scene_;
    std::shared_ptr<const mg::roll::Scene> wholeScene_;  // MG-1562: set while bars are isolated
    const mg::TimeMap* timeMap_ = nullptr;
    mg::roll::LayerOrder order_;
    mg::roll::Viewport vp_;
    mg::roll::RenderTheme theme_;
    mg::roll::RenderTheme tokenTheme_;                                 // MG-1558: theme_ before the system pairs
    std::optional<mg::roll::SystemContrastPairs> systemContrast_;      // MG-1558
    mg::roll::RollGesture gesture_;
    mg::roll::EditSink* sink_ = nullptr;
    QString modeText_, statusText_, scopeText_, scopeModeText_, isolationText_;
    void updateAccessibleText();
    void handle(const mg::roll::GestureResult& r);
    QListWidget* pickList_ = nullptr;
    QPoint pickAt_;
    mg::roll::SnapSettings snap_{false, mg::roll::noteDivision(16)};
    std::vector<mg::roll::QuantizeChange> quantizePreview_;
    QString quantizeText_;
    mg::roll::WheelNavigator wheel_;
    static constexpr quint64 kWheelRestMs = 150;  // MG-1562: a longer rest starts a new wheel movement
    quint64 lastWheelMs_ = 0;
    bool keyboardAnchor(std::int64_t& x, std::int64_t& y) const;  // pointer over the roll -> true
    // MG-421 move and resize: Shift during a drag constrains a move to one axis; hovering a start/end handle shows a
    // resize cursor and hint; Alt+Shift+Left/Right resize the end edge and Alt+Ctrl+Left/Right the start edge; Escape
    // and focus loss cancel a drag and restore the selection from before the press (no edit).
    void updateHover(const QPoint& p);
    const mg::Composition* song_ = nullptr;
    std::optional<mg::Tick> listenAt_;  // MG-2218: start of the step last listened to
    StableId listenCursor_ = 0;         // the note cursor at that time
    QString placeText_;
    void reachPlace(mg::Tick at);
    void moveNoteCursor(mg::roll::CursorStep step, bool extend);
    mg::roll::NoteAuthorship authorship_;  // MG-1567
    bool authorshipSet_ = false;
    mg::roll::GuideSettings guides_{false, false};
    mg::roll::NoteClipboard clipboard_;
    std::function<mg::PrivateMarks()> presentMarks_;
    std::function<std::uint64_t()> songNumber_;
    std::uint64_t clipboardSong_ = 0;  // songNumber_ when the notes were copied
    QListWidget* findingsList_ = nullptr;          // MG-1565
    std::vector<mg::theory::Finding> findings_;    // MG-1565
    QMenu* noteMenu_ = nullptr;                    // MG-1565
    StableId menuCursor_ = 0;                      // MG-1565: the cursor note when the menu opened
    void placeFindings();
    void showFindingPlace(StableId noteId);
    mg::roll::TrackMapping mapping_;
    mg::roll::PasteMode pasteMode_ = mg::roll::PasteMode::Merge;  // MG-3777
    int nextPasteBar_ = -1;
    bool submitPaste(const mg::roll::NoteEdit& edit, int bar, std::size_t barSpan);
    void cancelGesture();
    bool hoverHint_ = false;
    void syncPickList();  // show/hide/refresh the list from the gesture's pick state
    bool pitchView_ = false;                // MG-426
    std::optional<mg::roll::ProposalDiff> proposal_;  // MG-427
    QStringList proposalLines_;
    QString proposalNotice_;
    mutable std::optional<std::uint64_t> sceneFingerprint_;  // MG-551 follow-up: lazy (a full pass over every note)
    QImage frame_;  // MG-3081: the last painted picture, reused for its memory
    mutable mg::roll::GridCache gridCache_;  // MG-430: bounded cache of background rows and grid lines
    mg::roll::RenderPreference renderPref_ = mg::roll::RenderPreference::Off;  // MG-429
    mg::roll::BackendDecision decision_;
    QWidget* glSurface_ = nullptr;
    int paintedFrames_ = 0;
    bool contextLostBefore_ = false;
    bool probeInjected_ = false;
    mg::roll::RenderProbe injectedProbe_;
    bool glSurfaceEnabled_ = true;              // MG-549 test hook
    bool remoteNow_ = false;                    // MG-549: the watch saw a remote session
    std::function<bool()> remoteReader_;        // MG-549: empty = gui::isRemoteSessionNow
    QTimer* remoteTimer_ = nullptr;             // MG-549: kRemoteRecheckMs while accelerated
    void applyRenderDecision();
    void onContextLost();
    mg::roll::PlayheadView playhead_;       // MG-428
    mg::roll::FollowController follow_;     // MG-428
    QString playbackStatus_;
    void followPlayhead();
    bool followScrolling_ = false;
    void requestSeek(mg::Tick tick);
    mg::roll::LanePresentation lanes_;      // MG-426: last published presentation
    void refreshLanes();                    // recompute; emits lanePresentationChanged when it differs
    mutable RollAccessState a11y_;          // MG-530
    void zoomTo(const mg::roll::Viewport& next);  // MG-1566: setViewport and one step of the zoom history
    mg::roll::ZoomHistory zoomHistory_;
    mg::roll::SelectionHistory selectionHistory_;  // MG-1575
    QListWidget* reasons_ = nullptr;               // MG-1566
    void placeReasons();
    bool drumFold_ = false;                        // MG-1503
    std::vector<int> addedDrumRows_;
    std::optional<mg::roll::Viewport> unfolded_;   // the view from before folding
    void refreshDrumRows(bool keepDrag = false);
    mg::roll::VelocityAudition audition_;          // MG-1560
    bool hearMoves_ = false;
    int heardPitch_ = -1;
    void hearDrag();
    void stopHearing();
    bool wideScope_ = false;                       // MG-1574
};

}  // namespace mg::gui

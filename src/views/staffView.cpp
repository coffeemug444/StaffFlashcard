#include "staffView.hpp"

#include "bs_assert.hpp"
#include "ui/animation.hpp"
#include "ui/canvas.hpp"
#include "ui/shapes.hpp"
#include "ui/text.hpp"
#include "ui/theme.hpp"
#include "views/fretboardView.hpp"
#include "views/glowTexture.hpp"
#include "views/staffNotation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <string>

namespace
{

using notation::NOTE_X;

constexpr float CENTER_X = ui::CANVAS_SIZE.x / 2.f;
constexpr float STAFF_LEFT = 110.f;
constexpr float STAFF_WIDTH = ui::CANVAS_SIZE.x - (2.f * STAFF_LEFT);
constexpr float CLEF_X = STAFF_LEFT + 170.f;
constexpr float KEY_SIGNATURE_X = STAFF_LEFT + 116.f;

// Notes stay clear of the longest key signature. When reading ahead, the next
// notes follow at equal distances.
constexpr float QUEUE_STEP = 105.f;
constexpr float UPCOMING_OPACITY = 0.4f;
constexpr float SET_LABEL_Y = 62.f;

constexpr float TITLE_TOP = 26.f;
constexpr float DETAIL_TOP = 54.f;
constexpr float HINT_TOP = 584.f;
constexpr float SECOND_HINT_TOP = 606.f;

constexpr sf::FloatRect FRETBOARD_AREA{{170.f, 466.f}, {620.f, 112.f}};
constexpr float COUNTDOWN_TOP = 218.f;
constexpr float SPRINT_FINAL_SECONDS = 10.f;
constexpr float REVEAL_FADE_SECONDS = 0.4f;

constexpr float GHOST_ALPHA = 90.f;

std::string_view hintFor(const Exercise& exercise)
{
   if (std::holds_alternative<Freeplay>(exercise))
   {
      return "Play any note to see it on the staff";
   }
   if (std::holds_alternative<Piece>(exercise))
   {
      return "Play the piece at your own pace; the notes follow you";
   }
   if (const auto* chords = std::get_if<ChordPractice>(&exercise))
   {
      return chords->unit == "chord" ? "Play the chord shown on the staff"
                                     : "Play both notes shown on the staff together";
   }
   return "Play the note shown on the staff";
}

// The key signature the exercise is written in, if any.
const KeySignature* keySignatureOf(const Exercise& exercise)
{
   if (const auto* freeplay = std::get_if<Freeplay>(&exercise))
   {
      return &freeplay->key_signature;
   }
   if (const auto* piece = std::get_if<Piece>(&exercise))
   {
      return &piece->key_signature;
   }
   if (const auto* notes = std::get_if<NotePractice>(&exercise);
       notes != nullptr and notes->key_signature.has_value())
   {
      return &*notes->key_signature;
   }
   return nullptr;
}

// How far the queue still has to move after a note was answered.
float queueSlide(float arrival)
{
   return QUEUE_STEP * (1.f - arrival);
}

} // namespace

StaffView::StaffView()
   : m_glow_texture{makeGlowTexture()}
{
}

void StaffView::update(const PracticeSession& session, PracticeSession::TimePoint now)
{
   m_sheet.update(session, now);
}

void StaffView::draw(
   sf::RenderTarget& target,
   const PracticeSession& session,
   const Style& style,
   PracticeSession::TimePoint now) const
{
   drawTexts(target, session);
   if (session.follows())
   {
      m_sheet.draw(target, session, style.arrival);
      drawReveal(target, session, now);
      return;
   }
   drawStaff(target, session.exercise());
   drawReveal(target, session, now);
   drawSprint(target, session, now);
   if (session.notes().empty() or session.phase(now) == PracticeSession::Phase::COUNTDOWN)
   {
      return;
   }

   // In a queue the current note slides into place and brightens.
   Style current = style;
   if (session.readsAhead())
   {
      current.transform = sf::Transform{}.translate({queueSlide(style.arrival), 0.f});
      current.opacity = std::lerp(UPCOMING_OPACITY, 1.f, style.arrival);
      drawUpcoming(target, session, style.arrival);
   }
   drawCurrent(target, session, current, now);
}

void StaffView::drawCurrent(
   sf::RenderTarget& target,
   const PracticeSession& session,
   const Style& style,
   PracticeSession::TimePoint now) const
{
   const theme::Theme& theme = theme::current();
   const sf::RenderStates states{style.transform};
   notation::drawLedgerLines(
      target, session.notes(), ui::faded(theme.ledger, style.opacity), states);

   const float intensity = session.feedbackIntensity(now);
   if (intensity > 0.f)
   {
      if (session.feedback() == PracticeSession::Feedback::CORRECT)
      {
         std::vector<NoteOctave> notes;
         std::ranges::transform(
            session.notes(), std::back_inserter(notes), &SpelledNote::note);
         drawGlow(target, notes, style, intensity);
      }
      else
      {
         drawGlow(target, session.matchedNotes(), style, intensity);
         drawGhosts(target, session.ghostNotes(), intensity);
      }
   }
   notation::drawNotes(target, session.notes(), ui::faded(theme.note, style.opacity), states);
}

void StaffView::drawUpcoming(
   sf::RenderTarget& target,
   const PracticeSession& session,
   float arrival)
{
   const theme::Theme& theme = theme::current();
   const std::deque<PracticeSession::Target>& queue = session.queue();
   const bool several_sets = std::ranges::any_of(queue, [&](const auto& upcoming) {
      return upcoming.title != queue.front().title;
   });
   for (std::size_t i = 1; i < queue.size(); ++i)
   {
      // The last one may have just joined the queue.
      const bool joined = i + 1 == queue.size() and session.queueGrew();
      const float opacity = UPCOMING_OPACITY * (joined ? arrival : 1.f);
      const float x = (static_cast<float>(i) * QUEUE_STEP) + queueSlide(arrival);
      const sf::RenderStates states{sf::Transform{}.translate({x, 0.f})};
      notation::drawLedgerLines(target, queue[i].notes, ui::faded(theme.ledger, opacity), states);
      notation::drawNotes(target, queue[i].notes, ui::faded(theme.note, opacity), states);
      if (several_sets)
      {
         sf::Text label = ui::makeText(queue[i].title, 15.f, true);
         label.setFillColor(ui::faded(theme.text_title, opacity / UPCOMING_OPACITY * 0.7f));
         const sf::FloatRect bounds = label.getGlobalBounds();
         label.move(sf::Vector2f{NOTE_X + x, SET_LABEL_Y} - bounds.getCenter());
         target.draw(label);
      }
   }
}

void StaffView::drawTexts(sf::RenderTarget& target, const PracticeSession& session)
{
   const auto draw = [&](std::string_view text, float size, float top,
                         ui::Label::ColorRole color, bool bold) {
      ui::Label label{text, size, color, bold};
      label.placeCentered(CENTER_X, top);
      target.draw(label);
   };
   using theme::Theme;
   draw(session.title(), 24.f, TITLE_TOP, &Theme::text_title, true);
   draw(session.detail(), 14.f, DETAIL_TOP, &Theme::text_muted, false);
   draw(hintFor(session.exercise()), 15.f, HINT_TOP, &Theme::text_secondary, false);
   draw("Backspace: finish", 13.f, SECOND_HINT_TOP, &Theme::text_muted, false);
}

void StaffView::drawSprint(
   sf::RenderTarget& target,
   const PracticeSession& session,
   PracticeSession::TimePoint now)
{
   if (not session.isSprint())
   {
      return;
   }
   if (session.phase(now) == PracticeSession::Phase::COUNTDOWN)
   {
      const int seconds = static_cast<int>(std::ceil(session.secondsUntilStart(now)));
      ui::Label countdown{std::to_string(seconds), 110.f, &theme::Theme::note, true};
      countdown.placeCentered(NOTE_X, COUNTDOWN_TOP);
      target.draw(countdown);
   }

   const float left = session.secondsLeft(now);
   ui::Label timer{
      std::to_string(static_cast<int>(std::ceil(left))) + " s",
      30.f,
      left <= SPRINT_FINAL_SECONDS ? &theme::Theme::text_error : &theme::Theme::text_primary,
      true};
   timer.placeLeft(ui::CANVAS_MARGIN, TITLE_TOP);
   target.draw(timer);
   ui::Label score{
      std::to_string(session.answers().size()) + " answered",
      16.f,
      &theme::Theme::text_secondary};
   score.placeLeft(ui::CANVAS_MARGIN, TITLE_TOP + 38.f);
   target.draw(score);
}

void StaffView::drawReveal(
   sf::RenderTarget& target,
   const PracticeSession& session,
   PracticeSession::TimePoint now)
{
   if (not session.isRevealed(now))
   {
      return;
   }
   std::vector<ui::FretMarker> markers;
   for (const FretPlace& place : session.places())
   {
      markers.push_back({.place = place, .color = theme::current().marker});
   }
   const float opacity = std::min(session.revealSeconds(now) / REVEAL_FADE_SECONDS, 1.f);
   ui::drawFretboard(target, FRETBOARD_AREA, markers, opacity);
}

void StaffView::drawStaff(sf::RenderTarget& target, const Exercise& exercise)
{
   const theme::Theme& theme = theme::current();
   for (int line = notation::BOTTOM_LINE; line <= notation::TOP_LINE; line += 2)
   {
      notation::drawLine(target, line, STAFF_LEFT, STAFF_WIDTH, theme.staff);
   }
   notation::drawClef(target, CLEF_X, theme.clef);
   if (const KeySignature* key = keySignatureOf(exercise))
   {
      notation::drawKeySignature(target, *key, KEY_SIGNATURE_X, theme.clef);
   }
}

void StaffView::drawGlow(
   sf::RenderTarget& target,
   const std::vector<NoteOctave>& notes,
   const Style& style,
   float intensity) const
{
   const std::vector<float> offsets = notation::noteOffsets(notes);
   sf::Sprite glow{m_glow_texture};
   glow.setOrigin(sf::Vector2f{m_glow_texture.getSize()} / 2.f);
   glow.setColor(ui::faded(theme::current().glow, intensity * style.opacity));
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      glow.setPosition(notation::notePosition(notes.at(i), offsets.at(i)));
      target.draw(glow, sf::RenderStates{style.transform});
   }
}

void StaffView::drawGhosts(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   float intensity) const
{
   if (notes.empty())
   {
      return;
   }

   // Composite the whole layer once, at the target's resolution, so that
   // overlapping shapes do not accumulate opacity.
   if (m_ghost_texture.getSize() != target.getSize())
   {
      bs_assert(m_ghost_texture.resize(target.getSize()), "Could not create the ghost texture");
   }
   m_ghost_texture.setView(target.getView());
   m_ghost_texture.clear(sf::Color::Transparent);
   const sf::Color color = theme::current().ghost;
   notation::drawLedgerLines(m_ghost_texture, notes, color);
   notation::drawNotes(m_ghost_texture, notes, color);
   m_ghost_texture.display();

   sf::Sprite ghosts{m_ghost_texture.getTexture()};
   ghosts.setColor({255, 255, 255, static_cast<std::uint8_t>(GHOST_ALPHA * intensity)});
   const sf::View view = target.getView();
   target.setView(sf::View{sf::FloatRect{{0.f, 0.f}, sf::Vector2f{target.getSize()}}});
   target.draw(ghosts);
   target.setView(view);
}

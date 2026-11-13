/*

  A3 Motion UI
  Copyright (C) 2023 Patric Schmitz

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.

*/

#pragma once

#include <a3-motion-engine/tempo/ExternalTempo.hh>

#include <JuceHeader.h>

#include <optional>
#include <a3-motion-engine/preview/MusicPreview.hh>

#include <a3-motion-engine/MotionEngine.hh>
#include <a3-motion-engine/OscAddresses.hh>
#include <a3-motion-ui/osc/VuRouting.hh>

namespace a3
{

/** Parses/routes incoming OSC messages (VU meters, external beat clock) —
 *  extracted from A3MotionUIComponent::oscMessageReceived. Has no
 *  juce::Component dependency so it's directly unit-testable; visual
 *  side-effects are reported through Listener instead of being applied
 *  directly. */
/** Grid points the IEM EnergyVisualizer sends per message. */
constexpr int energyGridPointCount = 426;

class OscMessageHandler
{
public:
  struct Listener
  {
    virtual ~Listener () = default;

    // Which meter feeds which of these is VuRouting's business. One meter
    // may feed two: the main sub is the glow and the first master meter.
    // Channels 0-3: per-channel blob corona level (the input meters).
    virtual void onChannelVU (int channel, float peak, float rms) = 0;
    // The main sub -> sphere glow.
    virtual void onSubwooferVU (float peak, float rms) = 0;
    // Main tops 1-4 -> the towers' lights (speakerIndex 0-3).
    virtual void onSpeakerVU (int speakerIndex, float peak, float rms) = 0;
    // The mixer's master column, meter 0 (sub) to numMasterColumnMeters - 1.
    virtual void onOutputVU (int meter, float peak, float rms) = 0;

    // /EnergyVisualizer/RMS: one value per grid point of the IEM plugin's
    // 426-point sphere, in the plugin's own order. The pointer is only valid
    // for the duration of the call.
    virtual void onEnergyGrid (float const *values, int count) = 0;

    // Always fires on /beat, for StatusBar's beat/BPM readout.
    virtual void onExternalBeatClock (int beat, int bar, float bpm) = 0;
    // Only fires on /beat while clockMode != 0 (EXT/PIO), for
    // LoopLengthDisplay's external-beat interpolation.
    virtual void onExternalBeatSync (int beat, int beatsPerBar) = 0;

    /** One per-channel value coming back from A3 Core -- in practice, the
     *  answer to /state/recall at start-up.
     *
     *  One call with a tag rather than five of the same shape. They differ
     *  only in which address carried them and which setter takes them, and
     *  five near-identical virtuals is five places for the sixth to be
     *  forgotten.
     *
     *  Units are the wire's, not normalised: azimuth -180..180 and elevation
     *  -90..90 in **degrees**; the two pots and the crossfade 0..1. (The OSC
     *  reference gives elevation as [0-1]; it is wrong, see
     *  issues/a3-core-position-hat-keinen-rueckweg-und-keinen-halter.md.)
     *
     *  Each value arrives as its own message -- there is no moment at which
     *  two of them are known together.
     *
     *  What to do with one is the listener's call, not this class's: whether
     *  a channel is playing a trajectory is state this parser has no
     *  business knowing. */
    enum class ChannelValue
    {
      Azimuth,
      Elevation,
      Pot1,
      Pot2,
      ThreeD,
    };

    virtual void onChannelValue (int channel, ChannelValue which,
                                 float value)
        = 0;

    /** One of the channel strip's controls, as A3 Core relays it back from
     *  REAPER.
     *
     *  `slot` is an index into OscAddresses::mixerChannel, which is indexed
     *  the same way as MixerControls.hh's mixerControlOrder -- so the caller
     *  turns it into a MixerControl with one array lookup. An index rather
     *  than the enum because that pairing is already the seam between the
     *  engine's address table and the ui's control list, and this file has no
     *  business learning a second vocabulary to cross it.
     *
     *  Separate from onChannelValue and its five-value tag on purpose. Those
     *  five are the room -- where a sound is, how wide, how filtered -- and
     *  three of them are things an action script drives. These eight are a
     *  mixing desk. One enum over thirteen values would put a gain and an
     *  azimuth in the same switch, and the first reader to add a case would
     *  have to work out which half they were in. */
    virtual void onMixerChannelValue (int channel, int slot, float value) = 0;

    /** The summing section, as A3 Core relays it back. `slot` indexes
     *  OscAddresses::mixerMaster, which follows masterControlOrder. */
    virtual void onMasterValue (int slot, float value) = 0;

    /** The one filter all four channels share. `slot` indexes
     *  OscAddresses::mixerFilter, which follows filterControlOrder.
     *
     *  `/fx/mode` arrives as a **number** here, 1 for high pass -- the
     *  spelling this device already sends on that address. The word the
     *  desk's LED reads travels `/fx/led`, which is the desk's own wire and
     *  not this one. */
    virtual void onFilterValue (int slot, float value) = 0;

    /** StemDeck's preview of the music (the `stemdeck.ahead` word, relayed by Core):
     *  where the audible deck is in its set and what comes next. Nothing:
     *  StemDeck said "none" -- no deck is heard, or it is not analysed. A
     *  message Motion cannot read is not reported at all, so the last good
     *  preview stands until it goes stale. */
    virtual void onMusicPreview (std::optional<MusicAhead> const &ahead) = 0;

    /** Pro-DJ LIVE switched on or off (the `prodj.live` word, from Core).
     *  Nothing arrives while the truth lacks the word. */
    virtual void onProdjLive (bool on) = 0;

    /** The pro-DJ's pointer (the `motion.pointer` word): phase 0 down,
     *  1 move, 2 up, then x and y as a share of the screen picture. Passed
     *  on as it came; the gate decides what it is worth. */
    virtual void onRemotePointer (int phase, float x, float y) = 0;

    /** Engine mode: what feeds `channel` (0-based), as Core says it: 0 =
     *  analog, k = deck k. Passed on as it came; ChannelSource.hh decides
     *  what an unknown value is. Nothing arrives while the truth lacks the
     *  word, so a listener that does not care may leave these two alone. */
    virtual void onChannelSource (int /*channel*/, int /*source*/) {}

    /** Engine mode: deck `deck` (1 = A) is present or not. */
    virtual void onStemdeckPresent (int /*deck*/, bool /*present*/) {}
    virtual void onStemdeckStereo (int /*deck*/, bool /*stereo*/) {}
  };

  OscMessageHandler (MotionEngine &engine, Listener &listener);

  /** The addresses and the meter routing, both from the one truth by
   *  default; set here by tests with a made-up one. Messages arrive through
   *  OSCReceiver::MessageLoopCallback, so these and handleMessage() are all
   *  on the message thread — no handover needed. */
  void setAddresses (OscAddresses const &addresses);
  void setVuRouting (VuRouting const &routing);

  void handleMessage (juce::OSCMessage const &message, int clockMode);

private:
  void routeMeter (int number, float peak, float rms);
  void routePreview (juce::OSCMessage const &message);
  void routeProdjLive (juce::OSCMessage const &message);
  void routePointer (juce::OSCMessage const &message);
  /** The two engine-mode words; true when `address` was one of them. */
  bool routeDeckWords (juce::String const &address,
                       juce::OSCMessage const &message);
  void routeChannelSide (std::size_t channel, std::size_t side, float peak,
                         float rms);

  /** The tempo the engine runs at in EXT and PIO, followed from the one each
   *  /beat reports. Only this handler's thread touches it. */
  ExternalTempoFollower _externalTempo;

  OscAddresses _addresses;
  VuRouting _vuRouting;

  /** The last reading of each side of each channel's input meter. The two
   *  sides arrive as two messages, and the louder one is shown, so the side
   *  that did not just arrive has to be remembered. */
  struct SideReading
  {
    float peak{ 0.f };
    float rms{ 0.f };
  };
  std::array<std::array<SideReading, 2>, 4> _channelSides{};

  MotionEngine &_engine;
  Listener &_listener;
};

}

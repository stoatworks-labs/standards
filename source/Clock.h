#pragma once

/**
	The field clock: seconds since the plugin's first frame, in double, from
	whatever the host hands SetTime.

	Three problems, all inherited from the fleet, one of them new here.

	**What unit is the host's clock in?** The FFGL header never says. Resolume
	sends milliseconds; the offline harness and oxbow send seconds. The unit is
	voted on against a steady wall clock over the first few frames (readout's
	voting, by way of cadence) and then stuck to. The harness DECLARES its
	unit, because it renders as fast as the GPU allows and there is nothing
	for the voting to measure.

	**Resolume's clock overflows a float.** It has been measured at ~499
	million ms, where a float resolves ~0.03 s -- more than a field. So the
	clock is kept as an origin and an offset in double, the field arithmetic
	downstream is in integers, and nothing absolute ever reaches a shader.

	**A field store cannot be clamped the way an envelope can.** Cadence and
	the rest clamp every frame's delta into [1/240, 1/24] s. Here that would
	be wrong twice over: the harness drives the host at 600 frames a second so
	that field instants land on host frames exactly, and a clamped delta would
	quietly run the store at a quarter speed; and a store that falls behind
	does not want to catch up field by field anyway. So a delta is believed
	unless it is backwards or longer than half a second -- a scrub, a loop, a
	stall -- in which case the clock steps on by one nominal frame and
	carries on from there. The store sees a continuous clock either way.

	**Resolume draws each instant more than once** (preview, output,
	thumbnails), with SetTime repeating the same time. A draw whose host time
	moved by less than kRepeatSeconds is a repeat and moves nothing -- not the
	clock, not the vote's baseline -- for up to kMaxRepeats in a row; more is
	a host clock that has stopped, and the draws count again. Before the unit
	is settled the clock runs on the wall, which moves between the draws of
	one instant, so without this the preview and the output disagreed there.

	**The frame the unit is settled on** moves the clock by the host's own
	frame, the step the vote has just measured. It used to be treated as a
	jump across the two clocks: their difference is the host's origin, so it
	stepped one nominal frame plus whatever wall time the repeats had added
	(Resolume), or the whole difference when it was under half a second (a
	seconds host whose clock started just before the plugin's).
*/
namespace standards
{
class Clock
{
public:
	/// Advance to this frame. `hostTime` is whatever the host last handed to
	/// SetTime, or negative if it never has.
	void Update( double hostTime );

	/// Declare the host's unit instead of letting Update infer it.
	void SetScaleForTest( double scale )
	{
		clockScale = scale;
	}

	/// Stand in for the steady wall clock the unit is voted against, in
	/// seconds; negative goes back to the real one. The harness renders far
	/// faster than real time, so a vote measured against the real clock would
	/// never agree on a unit; with this it can run Resolume's milliseconds
	/// through the vote and the switch as a host at the stated rate would.
	void SetWallForTest( double seconds )
	{
		wallOverride = seconds;
	}

	/// The offline --clock check's negative control: keep the arithmetic in
	/// float, the way an absolute host clock would be if it reached a shader.
	void SetFloatForTest( bool on )
	{
		useFloat = on;
	}

	/// The negative control for the repeat guard and the switch
	/// (`kPerturbClockPerDraw`): the clock as it was before either, where
	/// every draw counted and the frame the unit settled on was a jump.
	void SetPerDrawForTest( bool on )
	{
		perDraw = on;
	}

	/// Seconds since the first frame. Monotonic.
	double Now() const
	{
		return now;
	}

	/// True on a frame whose delta was not believed.
	bool Jumped() const
	{
		return jumped;
	}

	/// True until the first Update.
	bool Fresh() const
	{
		return lastScaled < 0.0 && !started;
	}

	double ClockScale() const
	{
		return clockScale;
	}

	void Reset();

	/// Longer than this between two frames is a jump, not a frame.
	static constexpr double kMaxFrameSeconds = 0.5;
	/// What a jump advances the clock by.
	static constexpr double kNominalFrameSeconds = 1.0 / 60.0;
	/// A draw whose host time moved by less than this is a repeat of the last.
	static constexpr double kRepeatSeconds = 0.0005;
	/// More repeats than this in a row is a stopped host clock.
	static constexpr int kMaxRepeats = 8;

private:
	double clockScale   = 0.0;///< 0 undecided, 1 seconds, 0.001 milliseconds
	int secondsVotes    = 0;
	int millisVotes     = 0;
	double lastRawTime  = -1.0;
	double lastWallTime = -1.0;
	int repeatRun       = 0;

	bool started      = false;
	double lastScaled = -1.0;
	double anchor     = 0.0;///< the scaled host time the current run started at
	double offset     = 0.0;///< the clock's value at that moment
	double now        = 0.0;
	bool jumped       = false;
	bool useFloat     = false;
	double wallOverride = -1.0;
	bool perDraw        = false;
};

} // namespace standards

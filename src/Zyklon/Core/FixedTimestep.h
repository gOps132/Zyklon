#ifndef __FIXED_TIMESTEP_H__
#define __FIXED_TIMESTEP_H__

namespace Zyklon {

/*
 * Fixed-timestep accumulator ("Fix Your Timestep").
 *
 * Feed it the real frame time with advance(), then drain it with step() once
 * per simulation tick. alpha() is the leftover fraction of a tick in [0, 1)
 * used to interpolate rendering between the previous and current sim state.
 */
class FixedTimestep {
public:
	static constexpr double DEFAULT_STEP = 1.0 / 60.0;
	/* Longest frame we will simulate; avoids the spiral of death after
	 * stalls (breakpoints, window drags, asset loads). */
	static constexpr double DEFAULT_MAX_FRAME = 0.25;

	explicit FixedTimestep(double p_step = DEFAULT_STEP,
						   double p_max_frame = DEFAULT_MAX_FRAME)
		: m_step(p_step), m_max_frame(p_max_frame)
	{
	}

	void advance(double p_frame_time)
	{
		if (p_frame_time < 0.0)
			p_frame_time = 0.0;
		if (p_frame_time > m_max_frame)
			p_frame_time = m_max_frame;
		m_accumulator += p_frame_time;
	}

	/* Consumes one fixed step if available. */
	bool step()
	{
		if (m_accumulator < m_step)
			return false;
		m_accumulator -= m_step;
		return true;
	}

	double getStep() const { return m_step; }
	float alpha() const { return static_cast<float>(m_accumulator / m_step); }

private:
	double m_step;
	double m_max_frame;
	double m_accumulator = 0.0;
};

} // namespace Zyklon

#endif // __FIXED_TIMESTEP_H__

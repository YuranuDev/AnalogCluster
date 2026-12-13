#include "GaugeSpec.h"

#include <algorithm>

double GaugeSpec::angleFor(double value) const
{
    if (!std::isfinite(value))
        return parkAngle();
    const double span = m_max - m_min;
    if (span <= 0.0)
        return m_startAngle;
    const double t = std::clamp((value - m_min) / span, 0.0, 1.0 + m_overTravel);
    return m_startAngle + t * m_sweepAngle;
}

double GaugeSpec::valueForAngle(double angle) const
{
    if (m_sweepAngle == 0.0)
        return m_min;
    const double t = (angle - m_startAngle) / m_sweepAngle;
    return m_min + t * (m_max - m_min);
}

QString GaugeSpec::labelFor(double value) const
{
    double x = value * m_labelScale;
    if (std::abs(x) < 1e-9)
        x = 0.0;
    return QString::number(x, 'f', std::max(0, m_labelDecimals));
}

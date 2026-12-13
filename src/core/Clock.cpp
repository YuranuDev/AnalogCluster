#include "Clock.h"

#include <QElapsedTimer>

namespace Clock {

qint64 monoMs()
{
    static const QElapsedTimer timer = [] {
        QElapsedTimer t;
        t.start();
        return t;
    }();
    return timer.elapsed();
}

} // namespace Clock

#include "PerformanceMonitor.h"

#include "core/Clock.h"
#include "core/Log.h"

#include <QThread>

namespace deskbud {

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

PerformanceMonitor::PerformanceMonitor(const DesktopPlatform& platform, QObject* parent)
    : QObject(parent), m_platform(platform), m_last(platform.processUsage()), m_lastTime(monotonicSeconds())
{
    connect(&m_timer, &QTimer::timeout, this, &PerformanceMonitor::report);
    m_timer.start(5s);
}

void PerformanceMonitor::frameAdvanced(double seconds)
{
    ++m_frames;
    m_frameTime += seconds;
    m_worstFrame = std::max(m_worstFrame, seconds);
}

void PerformanceMonitor::report()
{
    const DesktopPlatform::ProcessUsage usage = m_platform.processUsage();
    const double now = monotonicSeconds();
    const double elapsed = now - m_lastTime;
    const double core = (usage.cpuSeconds - m_last.cpuSeconds) / elapsed * 100.0;
    qCInfo(lcRuntime).noquote() << u"stats: cpu %1% (%2% of one core), memory %3 MB, %4 updates/s, update %5 ms avg %6 ms max, %7 buds, %8 vertices"_s
                                       .arg(core / QThread::idealThreadCount(), 0, 'f', 2)
                                       .arg(core, 0, 'f', 1)
                                       .arg(usage.memoryMb, 0, 'f', 1)
                                       .arg(m_frames / elapsed, 0, 'f', 1)
                                       .arg(m_frames ? m_frameTime / m_frames * 1000.0 : 0.0, 0, 'f', 2)
                                       .arg(m_worstFrame * 1000.0, 0, 'f', 2)
                                       .arg(m_companions)
                                       .arg(m_vertices);
    m_last = usage;
    m_lastTime = now;
    m_frameTime = m_worstFrame = 0.0;
    m_frames = 0;
}

} // namespace deskbud

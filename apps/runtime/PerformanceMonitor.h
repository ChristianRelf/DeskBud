#pragma once

#include "DesktopPlatform.h"

#include <QObject>
#include <QTimer>

namespace deskbud {

// Logs CPU, memory and frame cost at a fixed interval. Enabled with --stats.
class PerformanceMonitor : public QObject {
    Q_OBJECT
public:
    PerformanceMonitor(const DesktopPlatform& platform, QObject* parent);

    void frameAdvanced(double seconds);
    void setCompanions(int count, int vertices) { m_companions = count; m_vertices = vertices; }

private:
    void report();

    const DesktopPlatform& m_platform;
    QTimer m_timer;
    DesktopPlatform::ProcessUsage m_last;
    double m_lastTime = 0.0;
    double m_frameTime = 0.0;
    double m_worstFrame = 0.0;
    int m_frames = 0;
    int m_companions = 0;
    int m_vertices = 0;
};

} // namespace deskbud

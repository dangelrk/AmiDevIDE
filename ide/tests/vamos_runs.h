#pragma once

#include "app/AppSettings.h"

#include <QProcess>

// vamos is optional: tests that need it skip when it is missing, and also
// when it is there but does not start (pipx after an update of Python).
inline bool vamosRuns()
{
    const QString vamos = AppSettings::instance().vamosProgram();
    if (vamos.isEmpty())
        return false;
    QProcess p;
    p.start(vamos, {QStringLiteral("--help")});
    return p.waitForFinished(30000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
}

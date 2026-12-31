#pragma once

#include "panes/Issue.h"

#include "aide/aide_evodiag.h"

#include <QList>
#include <QString>

// Reads E-VO's messages out of the build output: they take several lines
// and name no file, so unlike DiagnosticsParser this keeps a state for the
// duration of one build. See core's aide_evodiag.h for the format.
class EvoDiagnostics {
public:
    EvoDiagnostics();
    ~EvoDiagnostics();
    EvoDiagnostics(const EvoDiagnostics &) = delete;
    EvoDiagnostics &operator=(const EvoDiagnostics &) = delete;

    void reset();
    // The issues that are complete with this line, usually none.
    QList<Issue> feed(const QString &line);
    // What is still pending when the build is over.
    QList<Issue> finish();

    // The line without the console's CR counters and colours.
    static QString cleanLine(const QString &line);

private:
    AideEvoDiag m_state;
};

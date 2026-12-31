#include "EvoDiagnostics.h"

#include <cstdlib>

namespace {

void collect(AideIssue *issue, void *userdata)
{
    Issue out;
    out.severity = issue->severity == AIDE_ISSUE_ERROR ? IssueSeverity::Error : IssueSeverity::Warning;
    out.file = QString::fromUtf8(issue->file);
    out.line = issue->line;
    out.message = QString::fromUtf8(issue->message);
    aide_issue_release(issue);
    static_cast<QList<Issue> *>(userdata)->append(out);
}

} // namespace

EvoDiagnostics::EvoDiagnostics()
{
    aide_evodiag_init(&m_state);
}

EvoDiagnostics::~EvoDiagnostics()
{
    aide_evodiag_free(&m_state);
}

void EvoDiagnostics::reset()
{
    aide_evodiag_free(&m_state);
    aide_evodiag_init(&m_state);
}

QList<Issue> EvoDiagnostics::feed(const QString &line)
{
    QList<Issue> issues;
    const QByteArray utf8 = line.toUtf8();
    aide_evodiag_feed(&m_state, utf8.constData(), collect, &issues);
    return issues;
}

QList<Issue> EvoDiagnostics::finish()
{
    QList<Issue> issues;
    aide_evodiag_finish(&m_state, collect, &issues);
    return issues;
}

QString EvoDiagnostics::cleanLine(const QString &line)
{
    const QByteArray utf8 = line.toUtf8();
    char *clean = aide_evodiag_clean_line(utf8.constData());
    const QString result = QString::fromUtf8(clean);
    free(clean);
    return result;
}

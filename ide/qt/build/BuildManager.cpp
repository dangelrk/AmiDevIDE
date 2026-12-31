#include "BuildManager.h"
#include "ToolchainConfig.h"
#include "VcConfigGenerator.h"
#include "MakefileGenerator.h"
#include "DiagnosticsParser.h"
#include "IconWriter.h"
#include "project/Project.h"
#include "app/AppSettings.h"

#include <QDir>
#include <QStandardPaths>

BuildManager::BuildManager(QObject *parent)
    : QObject(parent)
    , m_process(new QProcess(this))
{
    m_process->setProcessChannelMode(QProcess::MergedChannels);
    connect(m_process, &QProcess::readyReadStandardOutput, this, &BuildManager::onReadyRead);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &BuildManager::onProcessFinished);
}

bool BuildManager::isRunning() const
{
    return m_process->state() != QProcess::NotRunning;
}

void BuildManager::stop()
{
    if (isRunning()) {
        m_stopRequested = true;
        m_process->kill();
    }
}

void BuildManager::startMake(const Project &project, const QString &target)
{
    if (isRunning())
        return;

    const AppSettings &settings = AppSettings::instance();
    ToolchainConfig toolchain(settings.toolchainRoot(), settings.aceRoot());

    if (project.language == ProjectLanguage::Evo) {
        toolchain.setEvo(settings.evoRoot(), settings.vamosProgram());
        // Both are optional parts of the toolchain, so say what is missing
        // instead of leaving it to a shell message from make.
        QStringList missing;
        if (!AppSettings::looksLikeEvo(settings.evoDir()))
            missing << tr("E-VO, the Amiga E compiler, is not in %1. Unpack https://aminet.net/dev/e/evo.lha "
                          "and set its directory under Options > Global Settings > E-VO root (in the source "
                          "tree: cmake --build build --target acd-evo).")
                           .arg(settings.evoDir());
        if (settings.vamosProgram().isEmpty())
#ifdef Q_OS_WIN
            missing << tr("vamos, which runs E-VO on this computer, was not found. Install it with "
                          "python -m pip install --user pipx, then python -m pipx install \"amitools[vamos]\", "
                          "or set it under Options > Global Settings > vamos program.");
#else
            missing << tr("vamos, which runs E-VO on this computer, was not found. Install it with "
                          "pipx install 'amitools[vamos]' (macOS: first brew install pipx) or set it under Options > Global Settings > vamos program.");
#endif
        if (!missing.isEmpty() && m_isBuildTarget) {
            emit started();
            for (const QString &text : missing) {
                emit outputLine(text);
                emit issueFound(Issue{IssueSeverity::Error, QString(), 0, text});
            }
            emit outputLine(tr("Only building Amiga E projects needs these; everything else works without."));
            emit finished(false, false);
            return;
        }
    }

    // vc.cfg is read by vc, which only a C project ever invokes.
    if (project.language == ProjectLanguage::C
        && !VcConfigGenerator::writeToProject(toolchain, project)) {
        emit outputLine(tr("Could not write build/vc.cfg"));
        emit finished(false, false);
        return;
    }
    if (!MakefileGenerator::writeToProject(toolchain, project)) {
        emit outputLine(tr("Could not write build/Makefile"));
        emit finished(false, false);
        return;
    }

    m_pendingLine.clear();
    m_evoDiagnostics.reset();
    m_process->setWorkingDirectory(project.projectRoot());

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    const QString pathSep =
#ifdef Q_OS_WIN
        QStringLiteral(";");
#else
        QStringLiteral(":");
#endif
    env.insert(QStringLiteral("PATH"), toolchain.root() + QStringLiteral("/bin") + pathSep + env.value(QStringLiteral("PATH")));
#ifdef Q_OS_WIN
    // At the end: Windows has programs of the same name (find, sort)
    const QString unixTools = AppSettings::unixToolsDir();
    if (!unixTools.isEmpty())
        env.insert(QStringLiteral("PATH"), env.value(QStringLiteral("PATH")) + pathSep + QDir::toNativeSeparators(unixTools));
#endif
    m_process->setProcessEnvironment(env);

    const QStringList args = {
        QStringLiteral("-f"), QStringLiteral("build/Makefile"),
        QStringLiteral("VBCC=%1").arg(toolchain.root()),
        QStringLiteral("E=%1").arg(toolchain.exeSuffix()),
        target,
    };

    emit started();
#ifdef Q_OS_WIN
    // Neither comes with Windows, so say it before make or CreateProcess
    // fails with less.
    QStringList missing;
    if (QStandardPaths::findExecutable(settings.makeProgram()).isEmpty())
        missing << tr("make was not found. Install MinGW, for example with "
                      "winget install BrechtSanders.WinLibs.POSIX.UCRT, or set mingw32-make.exe under "
                      "Options > Global Settings > make program.");
    if (!AppSettings::hasUnixTools())
        missing << tr("rm, mv and mkdir were not found. They come with Git for Windows: winget install Git.Git");
    if (!missing.isEmpty()) {
        for (const QString &text : missing) {
            emit outputLine(text);
            emit issueFound(Issue{IssueSeverity::Error, QString(), 0, text});
        }
        emit finished(false, false);
        return;
    }
#endif
    m_process->start(settings.makeProgram(), args);
}

void BuildManager::build(const Project &project)
{
    m_project = project;
    m_isBuildTarget = true;
    startMake(project, QStringLiteral("all"));
}

void BuildManager::clean(const Project &project)
{
    m_project = project;
    m_isBuildTarget = false;
    startMake(project, QStringLiteral("clean"));
}

void BuildManager::writeIconIfNeeded()
{
    if (m_project.program.type != ProgramConfig::Type::Wb)
        return;

    const QString binaryPath = MakefileGenerator::targetBinaryPath(m_project);
    const QString infoPath = binaryPath + QStringLiteral(".info");

    bool ok;
    if (m_project.program.iconMode == ProgramConfig::IconMode::File && !m_project.program.iconPath.isEmpty()) {
        ok = IconWriter::copyIcon(m_project.absolutePath(m_project.program.iconPath), infoPath,
                                   /*patchStackSize=*/true, m_project.program.stackSize);
    } else {
        ok = IconWriter::writeDefaultIcon(infoPath, m_project.program.stackSize);
    }
    if (!ok)
        emit outputLine(tr("Could not write Workbench icon %1").arg(infoPath));
}

void BuildManager::onReadyRead()
{
    m_pendingLine += QString::fromLocal8Bit(m_process->readAllStandardOutput());

    int newlineIndex;
    while ((newlineIndex = m_pendingLine.indexOf('\n')) >= 0) {
        QString line = m_pendingLine.left(newlineIndex);
        if (line.endsWith('\r'))
            line.chop(1);
        m_pendingLine.remove(0, newlineIndex + 1);

        handleLine(line);
    }
}

// The Makefile of an E-VO project names the sources relative to the project.
void BuildManager::reportEvoIssues(const QList<Issue> &issues)
{
    for (Issue issue : issues) {
        if (!issue.file.isEmpty())
            issue.file = m_project.absolutePath(issue.file);
        emit issueFound(issue);
    }
}

void BuildManager::handleLine(const QString &line)
{
    if (m_project.language == ProjectLanguage::Evo) {
        emit outputLine(EvoDiagnostics::cleanLine(line));
        reportEvoIssues(m_evoDiagnostics.feed(line));
        return;
    }
    emit outputLine(line);
    if (auto issue = DiagnosticsParser::parseLine(line))
        emit issueFound(*issue);
}

void BuildManager::onProcessFinished(int exitCode, QProcess::ExitStatus status)
{
    if (!m_pendingLine.isEmpty()) {
        handleLine(m_pendingLine);
        m_pendingLine.clear();
    }
    reportEvoIssues(m_evoDiagnostics.finish());

    const bool stopped = m_stopRequested;
    m_stopRequested = false;

    const bool success = !stopped && status == QProcess::NormalExit && exitCode == 0;
    if (success && m_isBuildTarget)
        writeIconIfNeeded();
    emit finished(success, stopped);
}

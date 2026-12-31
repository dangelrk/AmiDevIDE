#include "build/BuildManager.h"
#include "build/EvoDiagnostics.h"
#include "build/MakefileGenerator.h"
#include "build/ToolchainConfig.h"
#include "app/AppSettings.h"
#include "vamos_runs.h"
#include "index/EvoSymbolParser.h"
#include "project/Project.h"
#include "project/ProjectSettingsDialog.h"

#include <QComboBox>
#include <QDir>
#include <QScopeGuard>
#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

// Amiga E projects for the compiler E-VO: parser, Makefile, messages,
// project file and settings, and -- where E-VO and vamos are installed -- a
// real build through BuildManager.
class TstEvo : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void declarations();
    void commentsAndStrings();
    void modulesAndOptModule();
    void slashComments();
    void backToCIsSaved();
    void cleanKeepsModulesWithoutSource();
    void goldenHost();
    void goldenAmiga();
    void amigaRootOfTheUsersOwn();
    void modulesComeInOrder();
    void parentDirectoryImport();
    void cycleIsReported();
    void whatIsNotBuiltIsSaid();
    void optionsReachTheCompiler();
    void errorTakesSeveralLines();
    void warningsAndUnreferenced();
    void consoleOutputIsCleaned();
    void projectFileRoundTrip();
    void settingsDialogGreysOut();
    void missingCompilerIsNamed();
    void withoutVamosOnlyTheBuildFails();
    void realBuild();

private:
    void write(const QString &rel, const QByteArray &text);
    Project project(const QString &name, const QStringList &sources);
    QString makefile(const Project &p, AideMakeDialect dialect, const QString &root = QString());
    QString golden(const QString &name);
    static QString symbol(const EvoSymbolParser::Result &r, const QString &name);

    QTemporaryDir m_dir;
};

void TstEvo::initTestCase()
{
    QVERIFY(m_dir.isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("AmiDevIDE-tests"));
    QCoreApplication::setApplicationName(QStringLiteral("tst_evo"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.filePath(QStringLiteral("ini")));
}

void TstEvo::write(const QString &rel, const QByteArray &text)
{
    const QString path = m_dir.filePath(rel);
    QVERIFY(QDir().mkpath(QFileInfo(path).path()));
    QFile f(path);
    QVERIFY(f.open(QFile::WriteOnly | QFile::Truncate));
    f.write(text);
}

Project TstEvo::project(const QString &name, const QStringList &sources)
{
    Project p = Project::createMinimalEvo(QStringLiteral("demo"));
    p.sources.clear();
    for (const QString &s : sources)
        p.sources << SourceFile{s};
    QDir().mkpath(m_dir.filePath(name));
    p.save(m_dir.filePath(name + QStringLiteral("/demo.aproj")));
    return p;
}

QString TstEvo::makefile(const Project &p, AideMakeDialect dialect, const QString &root)
{
    ToolchainConfig tc(QStringLiteral("/fake/toolchain"));
    tc.setEvo(root, QString());
    return MakefileGenerator::generateForDialect(tc, p, dialect);
}

QString TstEvo::golden(const QString &name)
{
    QFile f(QStringLiteral(GOLDEN_DIR "/") + name);
    return f.open(QFile::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}

// "kind line signature scope", or "" if there is no such symbol
QString TstEvo::symbol(const EvoSymbolParser::Result &r, const QString &name)
{
    for (const Symbol &s : r.symbols)
        if (s.name == name)
            return QStringLiteral("%1|%2|%3|%4").arg(int(s.kind)).arg(s.line).arg(s.signature, s.scope);
    return QString();
}

void TstEvo::declarations()
{
    const auto r = EvoSymbolParser::parse(QStringLiteral(
        "CONST A=1, B=$20,\n"
        "      C=3\n"
        "ENUM ER_NONE, ER_MEM\n"
        "OBJECT win OF base\n"
        "  PRIVATE x:INT, y\n"
        "  title[20]:ARRAY OF CHAR\n"
        "ENDOBJECT\n"
        "DEF g:PTR TO win\n"
        "EXPORT PROC add(a,b=2) IS a+b\n"
        "PROC open(t) OF win HANDLE\n"
        "  DEF local\n"
        "loop:\n"
        "  local:=1; JUMP loop\n"
        "ENDPROC\n"
        "DEF late\n"), QStringLiteral("/p/a.e"));
    const auto k = [](SymbolKind kind) { return QString::number(int(kind)); };
    QCOMPARE(symbol(r, "A"), k(SymbolKind::Define) + "|1||");
    QCOMPARE(symbol(r, "C"), k(SymbolKind::Define) + "|2||");
    QCOMPARE(symbol(r, "ER_MEM"), k(SymbolKind::Define) + "|3||");
    QCOMPARE(symbol(r, "win"), k(SymbolKind::Struct) + "|4||");
    QCOMPARE(symbol(r, "x"), k(SymbolKind::StructMember) + "|5|INT|win");
    QCOMPARE(symbol(r, "title"), k(SymbolKind::StructMember) + "|6|ARRAY OF CHAR|win");
    QCOMPARE(symbol(r, "g"), k(SymbolKind::Variable) + "|8|PTR TO win|");
    QCOMPARE(symbol(r, "add"), k(SymbolKind::Function) + "|9|add(a,b=2)|");
    QCOMPARE(symbol(r, "open"), k(SymbolKind::Function) + "|10|open(t)|win");
    QCOMPARE(symbol(r, "loop"), k(SymbolKind::Label) + "|12||");
    QCOMPARE(symbol(r, "local"), QString());          // inside a PROC
    QCOMPARE(symbol(r, "late"), k(SymbolKind::Variable) + "|15||"); // after it
}

void TstEvo::commentsAndStrings()
{
    const auto r = EvoSymbolParser::parse(QStringLiteral(
        "/* nested /* PROC a() */ PROC b() */\n"
        "PROC main() -> PROC c()\n"
        "  WriteF('PROC d()\\n -> /* ')\n"
        "  x:=\"'\"\n"
        "ENDPROC\n"
        "PROC e() IS 0\n"), QStringLiteral("/p/a.e"));
    QCOMPARE(r.symbols.size(), 2);
    QCOMPARE(r.symbols[0].name, QStringLiteral("main"));
    QCOMPARE(r.symbols[1].name, QStringLiteral("e"));
    QCOMPARE(r.symbols[1].line, 6);
}

// E-VO also takes // for a comment, to the end of the line.
void TstEvo::slashComments()
{
    auto r = EvoSymbolParser::parse(QStringLiteral("MODULE '*greet', // first, PROC x()\n       '*calc'\nPROC main() IS 0\n"),
                                    QStringLiteral("/p/a.e"));
    QCOMPARE(r.modules, QStringList({"*greet", "*calc"}));
    QCOMPARE(r.symbols.size(), 1);
    QVERIFY(EvoSymbolParser::parse("// helpers, sums,\nOPT MODULE\n", "/p/a.e").isModule);
    QVERIFY(EvoSymbolParser::parse("// see src/*.e\nOPT MODULE\n", "/p/a.e").isModule);
    QVERIFY(EvoSymbolParser::parse("MODULE 'a//b'\nOPT MODULE\n", "/p/a.e").isModule);
}

void TstEvo::backToCIsSaved()
{
    Project p = project("back", {"src/main.e"});
    Project q;
    QVERIFY(q.load(p.filePath()));
    QCOMPARE(q.language, ProjectLanguage::Evo);
    q.language = ProjectLanguage::C;
    QVERIFY(q.save(p.filePath()));
    Project again;
    QVERIFY(again.load(p.filePath()));
    QCOMPARE(again.language, ProjectLanguage::C);
}

void TstEvo::cleanKeepsModulesWithoutSource()
{
    write("only/main.e", "PROC main() IS 0\n");
    const QString text = makefile(project("only", {"main.e", "gone.e"}), AIDE_MAKE_DIALECT_POSIX);
    QVERIFY(!text.mid(text.indexOf("\nclean:")).contains("gone.m"));
}

void TstEvo::modulesAndOptModule()
{
    auto r = EvoSymbolParser::parse(QStringLiteral(
        "OPT OSVERSION=37 -> OPT MODULE\n"
        "MODULE 'intuition/intuition', -> one\n"
        "       '*util/calc'\n"), QStringLiteral("/p/a.e"));
    QVERIFY(!r.isModule);
    QCOMPARE(r.modules, QStringList({"intuition/intuition", "*util/calc"}));
    r = EvoSymbolParser::parse(QStringLiteral("OPT PREPROCESS, MODULE\n"), QStringLiteral("/p/a.e"));
    QVERIFY(r.isModule);
}

static const char kMain[] = "MODULE '*util/calc', '*greet',\n       'exec/memory'\nPROC main()\n  greet(add(20,22))\nENDPROC\n";
static const char kGreet[] = "OPT MODULE\nMODULE '*util/calc'\nEXPORT PROC greet(n) IS WriteF('n=\\d\\n',add(n,1))\n";
static const char kCalc[] = "OPT MODULE\nEXPORT PROC add(a,b) IS a+b\n";

void TstEvo::goldenHost()
{
    write("gold/src/main.e", kMain);
    write("gold/src/greet.e", kGreet);
    write("gold/src/util/calc.e", kCalc);
    const Project p = project("gold", {"src/main.e", "src/greet.e", "src/util/calc.e"});
    QCOMPARE(makefile(p, AIDE_MAKE_DIALECT_POSIX), golden("evo_modules.makefile"));
}

void TstEvo::goldenAmiga()
{
    const Project p = project("gold", {"src/main.e", "src/greet.e", "src/util/calc.e"});
    QCOMPARE(makefile(p, AIDE_MAKE_DIALECT_AMIGADOS), golden("evo_modules.amiga.makefile"));
}

void TstEvo::amigaRootOfTheUsersOwn()
{
    const Project p = project("gold", {"src/main.e"});
    QVERIFY(makefile(p, AIDE_MAKE_DIALECT_AMIGADOS).contains("EVO = evo\n"));
    const QString drawer = makefile(p, AIDE_MAKE_DIALECT_AMIGADOS, "Dev:E/EVO");
    QVERIFY(drawer.contains("EVO = \"Dev:E/EVO/Bin/EVO\"\n"));
    QCOMPARE(makefile(p, AIDE_MAKE_DIALECT_AMIGADOS, "Dev:E/EVO/"), drawer);
    QVERIFY(makefile(p, AIDE_MAKE_DIALECT_AMIGADOS, "EVO:").contains("EVO = \"EVO:Bin/EVO\"\n"));
}

void TstEvo::modulesComeInOrder()
{
    // listed the wrong way round, and a module found whatever its case
    write("order/a.e", "MODULE '*B'\nPROC main() IS b()\n");
    write("order/b.e", "OPT MODULE\nMODULE '*c'\n");
    write("order/c.e", "OPT MODULE\n");
    const QString text = makefile(project("order", {"a.e", "b.e", "c.e"}), AIDE_MAKE_DIALECT_AMIGADOS);
    QVERIFY(text.contains("MODULES = c.m b.m\n"));
    QVERIFY(text.contains("b.m : b.e c.m\n"));
    QVERIFY(text.contains("$(TARGET) : a.e b.m\n"));
    // in the project's own directory there is nothing to change to
    QVERIFY(text.contains("\t$(EVO) \"b\" $(EVOFLAGS)\n"));
}

void TstEvo::parentDirectoryImport()
{
    write("up/src/main.e", "MODULE '*/lib/x'\nPROC main() IS 0\n");
    write("up/lib/x.e", "OPT MODULE\nMODULE '*/src/none', 'dos/dos', '*dh0:y', '*///z'\n");
    const QString text = makefile(project("up", {"src/main.e", "lib/x.e"}), AIDE_MAKE_DIALECT_POSIX);
    QVERIFY(text.contains("$(TARGET): src/main.e lib/x.m\n"));
    QVERIFY(text.contains("lib/x.m: lib/x.e\n"));
}

void TstEvo::cycleIsReported()
{
    write("cyc/main.e", "MODULE '*a'\nPROC main() IS 0\n");
    write("cyc/a.e", "OPT MODULE\nMODULE '*b'\n");
    write("cyc/b.e", "OPT MODULE\nMODULE '*a'\n");
    const QString text = makefile(project("cyc", {"main.e", "a.e", "b.e"}), AIDE_MAKE_DIALECT_POSIX);
    QVERIFY(text.contains("[E-VO] a.e: error: "));
    QVERIFY(text.contains("a.e <- b.e <- a.e)$(error E-VO)"));
    QVERIFY(!text.contains("$(TARGET):"));
    QVERIFY(text.contains("clean:\n"));
}

void TstEvo::whatIsNotBuiltIsSaid()
{
    write("rest/demo.e", "PROC main() IS 0\n");
    write("rest/other.e", "PROC main() IS 0\n");
    // the program is the source named like the binary, wherever it stands
    QString text = makefile(project("rest", {"other.e", "demo.e", "x.s"}), AIDE_MAKE_DIALECT_POSIX);
    QVERIFY(text.contains("$(TARGET): demo.e\n"));
    QVERIFY(text.contains("[E-VO] other.e: warning: "));
    QVERIFY(text.contains("[E-VO] x.s: warning: "));

    text = makefile(project("rest", {"x.s"}), AIDE_MAKE_DIALECT_POSIX);
    QVERIFY(text.contains("the project has no .e source"));
}

void TstEvo::optionsReachTheCompiler()
{
    Project p = project("gold", {"src/main.e"});
    QVERIFY(makefile(p, AIDE_MAKE_DIALECT_AMIGADOS).contains("EVOFLAGS = IGNORECACHE OPTI\n"));
    p.compiler.optLevel = 0;
    p.compiler.debugSymbols = true;
    p.compiler.extraCFlags = QStringList{"REG=5"};
    p.defines = QStringList{"LOUD", "BETA"};
    QVERIFY(makefile(p, AIDE_MAKE_DIALECT_AMIGADOS)
                .contains("EVOFLAGS = IGNORECACHE DEBUG REG=5 DEFINE LOUD BETA\n"));
    QVERIFY(!MakefileGenerator::needsStackObject(p));
}

// Recorded from E-VO 3.10.0 and 3.8.1.
void TstEvo::errorTakesSeveralLines()
{
    EvoDiagnostics d;
    QVERIFY(d.feed("[2/3] src/greet.e").isEmpty());
    QVERIFY(d.feed("0\rERROR: unknown identifier").isEmpty());
    QVERIFY(d.feed("LINE 4:   IF x=1 THEN y\x1b[43;32m:\x1b[0m").isEmpty());
    QList<Issue> issues = d.feed("make: *** [src/greet.m] Error 5");
    QCOMPARE(issues.size(), 1);
    QCOMPARE(issues[0].severity, IssueSeverity::Error);
    QCOMPARE(issues[0].file, QStringLiteral("src/greet.e"));
    QCOMPARE(issues[0].line, 4);
    QCOMPARE(issues[0].message, QStringLiteral("unknown identifier"));
    QVERIFY(d.finish().isEmpty());

    d.feed("[3/3] src/main.e");
    d.feed("ERROR: reading sourcefile didn`t succeed");
    issues = d.feed("WITH: main.e");
    QCOMPARE(issues.size(), 1);
    QCOMPARE(issues[0].message, QStringLiteral("reading sourcefile didn`t succeed: main.e"));

    d.feed("ERROR: the last line");
    QCOMPARE(d.finish().size(), 1);

    issues = d.feed("[E-VO] src/a.e: error: no order");
    QCOMPARE(issues.size(), 1);
    QCOMPARE(issues[0].file, QStringLiteral("src/a.e"));
}

void TstEvo::warningsAndUnreferenced()
{
    EvoDiagnostics d;
    d.feed("[1/1] src/warn.e");
    QList<Issue> issues = d.feed("WARNING: suspicious use of \"=\" in void expression(s). (line 3)");
    QCOMPARE(issues.size(), 1);
    QCOMPARE(issues[0].severity, IssueSeverity::Warning);
    QCOMPARE(issues[0].line, 3);
    QCOMPARE(issues[0].message, QStringLiteral("suspicious use of \"=\" in void expression(s)."));
    issues = d.feed("0\rUNREFERENCED: a(2),foo(5)");
    QCOMPARE(issues.size(), 2);
    QCOMPARE(issues[1].line, 5);
    QCOMPARE(issues[1].message, QStringLiteral("unreferenced: foo"));
    QVERIFY(d.feed("no errors").isEmpty());
}

void TstEvo::consoleOutputIsCleaned()
{
    QCOMPARE(EvoDiagnostics::cleanLine("0\r10\rlinking arrays ..."), QStringLiteral("linking arrays ..."));
    QCOMPARE(EvoDiagnostics::cleanLine("a\x1b[43;32m:\x1b[0m="), QStringLiteral("a:="));
    QCOMPARE(EvoDiagnostics::cleanLine(QString::fromUtf8("[1/1] src/\xD0\x9B" "ampa.e")), QString::fromUtf8("[1/1] src/\xD0\x9B" "ampa.e"));
    QCOMPARE(EvoDiagnostics::cleanLine("no errors\r"), QStringLiteral("no errors"));
}

void TstEvo::projectFileRoundTrip()
{
    const Project p = project("trip", {"src/main.e"});
    QFile f(p.filePath());
    QVERIFY(f.open(QFile::ReadOnly));
    QVERIFY(f.readAll().contains("\"language\": \"evo\""));
    Project loaded;
    QVERIFY(loaded.load(p.filePath()));
    QCOMPARE(loaded.language, ProjectLanguage::Evo);
}

void TstEvo::settingsDialogGreysOut()
{
    Project p = Project::createMinimalC(QStringLiteral("demo"));
    p.output.kind = OutputKind::Library;
    ProjectSettingsDialog dialog(p);
    QComboBox *language = nullptr, *cpu = nullptr;
    for (QComboBox *box : dialog.findChildren<QComboBox *>()) {
        if (box->findText("Amiga E (E-VO)") >= 0) language = box;
        if (box->findText("68020") >= 0) cpu = box;
    }
    QVERIFY(language && cpu);
    QVERIFY(cpu->isEnabledTo(&dialog));
    language->setCurrentText("Amiga E (E-VO)");
    QVERIFY(!cpu->isEnabledTo(&dialog));
    QCOMPARE(dialog.resultProject().language, ProjectLanguage::Evo);
    QCOMPARE(dialog.resultProject().output.kind, OutputKind::Executable);
    language->setCurrentText("C");
    QVERIFY(cpu->isEnabledTo(&dialog));
    QCOMPARE(dialog.resultProject().output.kind, OutputKind::Library);
}

void TstEvo::missingCompilerIsNamed()
{
    AppSettings::instance().setToolchainRoot(m_dir.filePath("nothing"));
    write("gold/src/main.e", kMain);
    BuildManager manager;
    QSignalSpy finished(&manager, &BuildManager::finished);
    QSignalSpy issues(&manager, &BuildManager::issueFound);
    manager.build(project("gold", {"src/main.e"}));
    QCOMPARE(finished.size(), 1);
    QCOMPARE(finished[0][0].toBool(), false);
    QVERIFY(issues.size() >= 1);
    QVERIFY(issues[0][0].value<Issue>().message.contains("E-VO"));
}

void TstEvo::withoutVamosOnlyTheBuildFails()
{
    const QByteArray home = qgetenv("HOME"), path = qgetenv("PATH");
    const auto restore = qScopeGuard([&] { qputenv("HOME", home); qputenv("PATH", path); });
    qputenv("HOME", m_dir.path().toUtf8());
#ifdef Q_OS_WIN
    // make and rm are found without the PATH, see AppSettings
    qputenv("PATH", qgetenv("SystemRoot") + "\\System32");
    if (AppSettings::instance().makeProgram() == QLatin1String("make") || !AppSettings::hasUnixTools())
        QSKIP("no MinGW or Git for Windows in a usual place");
#else
    qputenv("PATH", "/usr/bin:/bin");
#endif

    // an E-VO, so that only vamos is missing
    write("tc/sdk/EVO/Bin/EVO", "x");
    write("tc/sdk/EVO/Modules/x.m", "x");
    AppSettings &settings = AppSettings::instance();
    settings.setToolchainRoot(m_dir.filePath("tc"));
    settings.setVamosProgram(m_dir.filePath("gone/vamos"));
    if (!settings.vamosProgram().isEmpty())
        QSKIP("vamos is installed system-wide");

    write("novamos/src/main.e", "PROC main() IS 0\n");
    const Project p = project("novamos", {"src/main.e"});
    BuildManager manager;
    QSignalSpy finished(&manager, &BuildManager::finished);
    QSignalSpy issues(&manager, &BuildManager::issueFound);
    manager.build(p);
    QCOMPARE(finished.size(), 1);
    QCOMPARE(finished[0][0].toBool(), false);
    QCOMPARE(issues.size(), 1);
    QVERIFY(issues[0][0].value<Issue>().message.contains("vamos"));
    QVERIFY(!manager.isRunning());

    // cleaning up needs neither
    write("novamos/bin/demo", "x");
    manager.clean(p);
    QVERIFY(finished.wait(30000));
    QVERIFY(!QFile::exists(m_dir.filePath("novamos/bin/demo")));
    settings.setVamosProgram(QString());
}

void TstEvo::realBuild()
{
    AppSettings &settings = AppSettings::instance();
    settings.setToolchainRoot(QStringLiteral(TOOLCHAIN_ROOT));
    if (!AppSettings::looksLikeEvo(settings.evoDir()))
        QSKIP("no E-VO; run cmake --build build --target acd-evo");
    if (!vamosRuns())
        QSKIP("no working vamos; pipx install 'amitools[vamos]'");

    write("real one/src/main.e", kMain);
    write("real one/src/greet.e", kGreet);
    write("real one/src/util/calc.e", kCalc);
    Project p = project("real one", {"src/main.e", "src/greet.e", "src/util/calc.e"});

    BuildManager manager;
    QSignalSpy finished(&manager, &BuildManager::finished);
    QSignalSpy issues(&manager, &BuildManager::issueFound);
    QString log;
    connect(&manager, &BuildManager::outputLine, this, [&log](const QString &l) { log += l + '\n'; });

    manager.build(p);
    QVERIFY(finished.wait(120000));
    QVERIFY2(finished[0][0].toBool(), qPrintable(log));
    QCOMPARE(issues.size(), 0);
    QFile bin(MakefileGenerator::targetBinaryPath(p));
    QVERIFY(bin.open(QFile::ReadOnly));
    QCOMPARE(bin.read(4), QByteArray::fromHex("000003f3")); // HUNK_HEADER
    bin.close(); // Windows does not let make delete an open file
    QVERIFY(!QFile::exists(m_dir.filePath("real one/src/main")));

    // only what depends on greet is built again (make's clock: seconds)
    QTest::qWait(1100);
    log.clear();
    write("real one/src/greet.e", kGreet);
    manager.build(p);
    QVERIFY(finished.wait(120000));
    QVERIFY2(!log.contains("calc.e\n") && log.contains("src/greet.e") && log.contains("src/main.e"),
             qPrintable(log));

    QTest::qWait(1100);
    write("real one/src/greet.e", QByteArray(kGreet) + "PROC broken() IS nothere(1)\n");
    manager.build(p);
    QVERIFY(finished.wait(120000));
    QCOMPARE(finished.last()[0].toBool(), false);
    QVERIFY(!issues.isEmpty());
    const Issue issue = issues.last()[0].value<Issue>();
    QCOMPARE(issue.file, m_dir.filePath("real one/src/greet.e"));
    QCOMPARE(issue.line, 4);

    manager.clean(p);
    QVERIFY(finished.wait(60000));
    QVERIFY(!QFile::exists(m_dir.filePath("real one/src/util/calc.m")));
    QVERIFY(QFile::exists(m_dir.filePath("real one/src/util/calc.e")));
}

QTEST_MAIN(TstEvo)
#include "tst_evo.moc"

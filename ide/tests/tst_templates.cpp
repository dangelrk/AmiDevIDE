#include "app/AppSettings.h"
#include "vamos_runs.h"
// Project templates (core/aide_templates.h, ide/templates/): the list,
// what a template sets on a project, writing its files (never over an
// existing one), the generated table being current -- and, when the
// toolchain is bootstrapped, that every template really builds into an
// AmigaOS executable (or .library) with the Makefile the IDE generates.

#include <QtTest>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSet>
#include <QTemporaryDir>

#include "aide/aide_templates.h"
#include "build/MakefileGenerator.h"
#include "build/ToolchainConfig.h"
#include "build/VcConfigGenerator.h"
#include "project/Project.h"
#include "project/ProjectTemplates.h"
#include "sdk/SdkRegistry.h"

class TstTemplates : public QObject {
    Q_OBJECT

private slots:
    void list();
    void configure();
    void writeNeverOverwrites();
    void expand();
    void generatedDataIsCurrent();
    void everyTemplateBuilds();
};

void TstTemplates::list()
{
    int n = 0;
    const AideTemplate *all = aide_template_list(&n);
    QVERIFY(n >= 8);
    QCOMPARE(QString::fromLatin1(all[0].id), QStringLiteral("minimal-c"));
    QSet<QString> ids;
    for (int i = 0; i < n; ++i) {
        const AideTemplate &t = all[i];
        QVERIFY2(!ids.contains(QString::fromLatin1(t.id)), t.id);
        ids << QString::fromLatin1(t.id);
        QVERIFY(t.fileCount > 0);
        QVERIFY(*t.nameDe && *t.nameEn && *t.descDe && *t.descEn);
        int sources = 0;
        for (int k = 0; k < t.fileCount; ++k) {
            QVERIFY(t.files[k].size > 0);
            QVERIFY(!QString::fromLatin1(t.files[k].path).startsWith(QLatin1Char('/')));
            sources += t.files[k].isSource;
        }
        QVERIFY2(sources > 0, t.id);
        QVERIFY(aide_template_find(t.id) == &t);
    }
    for (const char *id : {"minimal-c", "minimal-asm", "minimal-basic", "minimal-evo", "cli-tool", "mui-app",
                           "commodity", "ace-window", "shared-library"})
        QVERIFY2(ids.contains(QString::fromLatin1(id)), id);
    QVERIFY(aide_template_find("no-such-template") == nullptr);
    QVERIFY(aide_template_find(nullptr) == nullptr);
}

void TstTemplates::configure()
{
    Project p;
    p.name = QStringLiteral("Keep");
    ProjectTemplates::configure(&p, aide_template_find("mui-app"));
    QCOMPARE(p.name, QStringLiteral("Keep"));
    QCOMPARE(p.language, ProjectLanguage::C);
    QCOMPARE(p.program.type, ProgramConfig::Type::Wb);
    QVERIFY(p.sdks.selected.contains(QStringLiteral("mui-3.8")));
    QVERIFY(p.linker.libraries.contains(QStringLiteral("amiga")));
    QCOMPARE(p.program.stackSize, 16384);

    ProjectTemplates::configure(&p, aide_template_find("ace-window"));
    QCOMPARE(p.language, ProjectLanguage::Basic);
    QVERIFY(p.linker.libraries.isEmpty());
    QVERIFY(!p.sdks.selected.contains(QStringLiteral("mui-3.8")));

    ProjectTemplates::configure(&p, aide_template_find("shared-library"));
    QCOMPARE(p.output.kind, OutputKind::SharedLibrary);
}

void TstTemplates::writeNeverOverwrites()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Project p;
    p.name = QStringLiteral("Demo");
    p.output.binary = QStringLiteral("demo");
    p.setFilePathForTemplates(dir.filePath(QStringLiteral("Demo.aproj")));
    const AideTemplate *t = aide_template_find("mui-app");
    ProjectTemplates::configure(&p, t);

    bool ok = false;
    QStringList created = ProjectTemplates::write(&p, t, &ok);
    QVERIFY(ok);
    QCOMPARE(created.size(), t->fileCount);
    QVERIFY(QFile::exists(dir.filePath(QStringLiteral("src/main.c"))));
    QCOMPARE(p.sources.size(), 2);
    QVERIFY(p.headers.contains(QStringLiteral("src/muistubs.h")));
    QVERIFY(p.editor.openFiles.contains(QStringLiteral("src/main.c")));
    QCOMPARE(p.editor.activeFile, QStringLiteral("src/main.c"));

    QFile main(dir.filePath(QStringLiteral("src/main.c")));
    QVERIFY(main.open(QFile::ReadOnly));
    const QByteArray text = main.readAll();
    main.close();
    QVERIFY(text.contains("$VER: demo 1.0 ("));
    QVERIFY(text.contains("MUIA_Application_Title,       \"Demo\""));
    QVERIFY(!text.contains("@NAME@") && !text.contains("@BINARY@") && !text.contains("@DATE@"));

    // a second time: nothing written, nothing listed twice, the user's
    // version of a file stays
    QVERIFY(main.open(QFile::WriteOnly));
    main.write("mine\n");
    main.close();
    created = ProjectTemplates::write(&p, t, &ok);
    QVERIFY(ok);
    QVERIFY(created.isEmpty());
    QCOMPARE(p.sources.size(), 2);
    QVERIFY(main.open(QFile::ReadOnly));
    QCOMPARE(main.readAll(), QByteArray("mine\n"));

    // "New Project" still gets the shared-library starter files only
    Project lib;
    lib.setFilePathForTemplates(dir.filePath(QStringLiteral("lib/L.aproj")));
    QVERIFY(ProjectTemplates::apply(&lib).isEmpty());   // an executable: nothing
    lib.output.kind = OutputKind::SharedLibrary;
    QCOMPARE(ProjectTemplates::apply(&lib).size(), 3);
    QCOMPARE(lib.sources.size(), 2);                     // testprog.c is not a source
}

void TstTemplates::expand()
{
    static const char data[] = "@NAME@|@BINARY@|@DATE@|@NAM|@";
    AideTemplateFile f = { "x", 1, 0, 0, data, sizeof(data) - 1 };
    size_t len = 0;
    char *out = aide_template_expand(&f, "N", "", "1.2.2026", &len);
    QVERIFY(out);
    QCOMPARE(QByteArray(out, (int)len), QByteArray("N|N|1.2.2026|@NAM|@"));
    free(out);
    out = aide_template_expand(&f, "a\"b\\c", "x", "1.2.2026", &len);   // quote, backslash
    QVERIFY(out);
    QCOMPARE(QByteArray(out, (int)len), QByteArray("a_b_c|x|1.2.2026|@NAM|@"));
    free(out);
}

void TstTemplates::generatedDataIsCurrent()
{
    // On Windows python3 is often only the link to the Microsoft Store.
    QString python;
    for (const QString &name : {QStringLiteral("python3"), QStringLiteral("python")}) {
        const QString hit = QStandardPaths::findExecutable(name);
        if (python.isEmpty() && !hit.isEmpty() && QProcess::execute(hit, {QStringLiteral("--version")}) == 0)
            python = hit;
    }
    if (python.isEmpty())
        QSKIP("no python3");
    QProcess p;
    p.start(python, {QStringLiteral(AIDE_SOURCE_ROOT "/core/tools/gen_templates.py"), QStringLiteral("--check")});
    QVERIFY(p.waitForFinished(30000));
    QVERIFY2(p.exitCode() == 0, p.readAllStandardOutput().constData());
}

// Builds every template with the Makefile and vc.cfg the IDE writes
// (as BuildManager does) and checks the result is a hunk file.
void TstTemplates::everyTemplateBuilds()
{
    const QString root = QStringLiteral(TOOLCHAIN_ROOT);
    if (!AppSettings::looksLikeToolchain(root) || !QDir(root + QStringLiteral("/sdk/NDK_3.2")).exists())
        QSKIP("toolchain not bootstrapped; run cmake --build build --target acd-toolchain");
    const QString make = QStandardPaths::findExecutable(AppSettings::instance().makeProgram());
    if (make.isEmpty())
        QSKIP("no make");

    ToolchainConfig toolchain(root);
    SdkRegistry::instance().reload(root);

    int n = 0;
    const AideTemplate *all = aide_template_list(&n);
    for (int i = 0; i < n; ++i) {
        const AideTemplate *t = &all[i];
        if (t->language == AIDE_LANG_BASIC && !QDir(root + QStringLiteral("/sdk/ACE")).exists())
            continue;
        if (t->language == AIDE_LANG_EVO) {
            const QString vamos = AppSettings::instance().vamosProgram();
            if (!AppSettings::looksLikeEvo(root + QStringLiteral("/sdk/EVO")) || !vamosRuns())
                continue;
            toolchain.setEvo(QString(), vamos);
        }
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Project p;
        p.name = QStringLiteral("Tpl");
        p.output.binary = t->outputKind == AIDE_OUTPUT_SHARED_LIBRARY ? QStringLiteral("tpl.library")
                                                                     : QStringLiteral("tpl");
        p.setFilePathForTemplates(dir.filePath(QStringLiteral("Tpl.aproj")));
        ProjectTemplates::configure(&p, t);
        bool ok = false;
        ProjectTemplates::write(&p, t, &ok);
        QVERIFY2(ok, t->id);
        QVERIFY(p.save(dir.filePath(QStringLiteral("Tpl.aproj"))));
        if (p.language == ProjectLanguage::C)
            QVERIFY(VcConfigGenerator::writeToProject(toolchain, p));
        QVERIFY(MakefileGenerator::writeToProject(toolchain, p));

        QProcess proc;
        proc.setWorkingDirectory(dir.path());
        proc.setProcessChannelMode(QProcess::MergedChannels);
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        const QString unixTools = AppSettings::unixToolsDir();
        env.insert(QStringLiteral("PATH"), root + QStringLiteral("/bin") + QDir::listSeparator()
                                               + env.value(QStringLiteral("PATH"))
                                               + (unixTools.isEmpty() ? QString() : QDir::listSeparator() + unixTools));
        proc.setProcessEnvironment(env);
        proc.start(make, {QStringLiteral("-f"), QStringLiteral("build/Makefile"),
                          QStringLiteral("VBCC=%1").arg(root), QStringLiteral("E=%1").arg(toolchain.exeSuffix()),
                          QStringLiteral("all")});
        QVERIFY(proc.waitForFinished(120000));
        const QByteArray log = proc.readAll();
        QVERIFY2(proc.exitCode() == 0, (QByteArray(t->id) + ":\n" + log).constData());

        QFile bin(MakefileGenerator::targetBinaryPath(p));
        QVERIFY2(bin.open(QFile::ReadOnly), (QByteArray(t->id) + ": no binary\n" + log).constData());
        const QByteArray head = bin.read(4);
        QVERIFY2(head == QByteArray::fromHex("000003f3"), t->id);   // HUNK_HEADER
    }
}

QTEST_GUILESS_MAIN(TstTemplates)
#include "tst_templates.moc"

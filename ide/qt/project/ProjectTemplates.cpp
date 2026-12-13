#include "ProjectTemplates.h"
#include "ProjectAide.h"

#include "aide/aide_templates.h"

namespace ProjectTemplates {

void configure(Project *project, const AideTemplate *tpl)
{
    if (!project || !tpl)
        return;
    AideProject a;
    projectToAide(*project, &a);
    aide_template_configure(tpl, &a);
    aideToProject(a, project);
    aide_project_free(&a);
}

QStringList write(Project *project, const AideTemplate *tpl, bool *ok)
{
    QStringList created;
    if (ok)
        *ok = true;
    if (!project || !tpl)
        return created;

    AideProject a;
    AideStrList list;
    projectToAide(*project, &a);
    aide_strlist_init(&list);
    const QByteArray root = project->projectRoot().toUtf8();
    const int written = aide_template_write(tpl, &a, root.constData(), &list);
    aideToProject(a, project);
    for (size_t i = 0; i < list.count; ++i)
        created << QString::fromUtf8(list.items[i]);
    aide_strlist_free(&list);
    aide_project_free(&a);
    if (ok)
        *ok = written != 0;
    return created;
}

QStringList apply(Project *project)
{
    if (!project || !project->sources.isEmpty())
        return {};
    if (project->output.kind != OutputKind::SharedLibrary)
        return {};
    return write(project, aide_template_find("shared-library"));
}

QString name(const AideTemplate *tpl)
{
    return tpl ? QString::fromLatin1(tpl->nameEn) : QString();
}

QString description(const AideTemplate *tpl)
{
    return tpl ? QString::fromLatin1(tpl->descEn) : QString();
}

} // namespace ProjectTemplates

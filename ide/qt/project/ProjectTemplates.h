#pragma once

#include "Project.h"

#include <QString>
#include <QStringList>

struct AideTemplate;

// Starter files for a new project, from the templates in core/
// (aide_templates.h; the files live under ide/templates/).
//
// "New Project" deliberately creates an empty project -- files come from
// "Add New File to Project". Only a shared library gets its starter files
// even there: its romtag, init table and function-vector table have to be
// present and correct before anything links at all, and the vector order
// defines the LVOs. "New Project from Template..." offers every template.
namespace ProjectTemplates {

// Sets language, output kind, program type, startup, SDKs and link
// libraries from the template on `project` (before the settings dialog).
void configure(Project *project, const AideTemplate *tpl);

// Writes the template's files into the project's directory (never
// overwriting) and lists its sources/headers/open files. Returns the
// relative paths created; *ok (if given) is false if a file could not be
// written.
QStringList write(Project *project, const AideTemplate *tpl, bool *ok = nullptr);

// The shared-library starter set for a project of that kind without
// sources (the "New Project" case); does nothing otherwise.
QStringList apply(Project *project);

// Name and description for the UI (English: the Qt IDE speaks English).
QString name(const AideTemplate *tpl);
QString description(const AideTemplate *tpl);

}

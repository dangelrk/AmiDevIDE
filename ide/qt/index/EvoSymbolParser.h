#pragma once

#include "Symbol.h"

#include <QList>
#include <QString>
#include <QStringList>

// Amiga E (E-VO) parser for the symbol outline; see core's aide_evoparser.h.
namespace EvoSymbolParser {

struct Result {
    QList<Symbol> symbols;
    // MODULE '...' as written: "*util/calc" is the project's own module,
    // relative to the source, everything else lives in EModules:.
    QStringList modules;
    bool isModule = false; // OPT MODULE
};

Result parse(const QString &text, const QString &absoluteFilePath);

}

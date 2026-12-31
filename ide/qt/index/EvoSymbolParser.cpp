#include "EvoSymbolParser.h"

#include "aide/aide_evoparser.h"

// Thin adapter over the portable core/ implementation
// (core/src/aide_evoparser.c), shared with the Amiga/MUI build.

namespace EvoSymbolParser {

static SymbolKind toKind(AideSymbolKind k)
{
    switch (k) {
    case AIDE_SYM_VARIABLE:      return SymbolKind::Variable;
    case AIDE_SYM_DEFINE:        return SymbolKind::Define;
    case AIDE_SYM_STRUCT:        return SymbolKind::Struct;
    case AIDE_SYM_STRUCT_MEMBER: return SymbolKind::StructMember;
    case AIDE_SYM_LABEL:         return SymbolKind::Label;
    default:                     return SymbolKind::Function;
    }
}

Result parse(const QString &text, const QString &absoluteFilePath)
{
    const QByteArray textUtf8 = text.toUtf8();
    const QByteArray pathUtf8 = absoluteFilePath.toUtf8();

    AideEvoParseResult r;
    aide_evoparser_result_init(&r);
    aide_evoparser_parse(textUtf8.constData(), pathUtf8.constData(), &r);

    Result result;
    for (size_t i = 0; i < r.symbols.count; ++i) {
        const AideSymbol &a = r.symbols.items[i];
        Symbol s;
        s.name = QString::fromUtf8(a.name);
        s.kind = toKind(a.kind);
        s.file = QString::fromUtf8(a.file);
        s.line = a.line;
        s.signature = QString::fromUtf8(a.signature);
        s.scope = QString::fromUtf8(a.scope);
        result.symbols << s;
    }
    for (size_t i = 0; i < r.modules.count; ++i)
        result.modules << QString::fromUtf8(r.modules.items[i]);
    result.isModule = r.isModule != 0;

    aide_evoparser_result_free(&r);
    return result;
}

} // namespace EvoSymbolParser

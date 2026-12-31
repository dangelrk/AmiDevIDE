#include "EvoHighlighter.h"

#include "aide/aide_keywords.h"

#include <QRegularExpression>

namespace {

QSet<QString> toSet(const char *const *items, size_t count)
{
    QSet<QString> set;
    for (size_t i = 0; i < count; ++i)
        set.insert(QString::fromLatin1(items[i]));
    return set;
}

bool isIdent(QChar c)
{
    return c == QLatin1Char('_') || (c.unicode() < 128 && c.isLetterOrNumber());
}

bool isHex(QChar c)
{
    return c.isDigit() || (c.toLower() >= QLatin1Char('a') && c.toLower() <= QLatin1Char('f'));
}

} // namespace

EvoHighlighter::EvoHighlighter(QTextDocument *parent, const EditorTheme &theme)
    : QSyntaxHighlighter(parent)
{
    size_t count = 0;
    const char *const *words = aide_keywords_evo_keywords(&count);
    m_keywords = toSet(words, count);
    words = aide_keywords_evo_functions(&count);
    m_functions = toSet(words, count);

    m_keywordFormat.setForeground(theme.keyword);
    m_keywordFormat.setFontWeight(QFont::Bold);
    m_functionFormat.setForeground(theme.function);
    m_labelFormat.setForeground(theme.label);
    m_labelFormat.setFontWeight(QFont::Bold);
    m_numberFormat.setForeground(theme.number);
    m_preprocFormat.setForeground(theme.preprocessor);
    m_stringFormat.setForeground(theme.string);
    m_commentFormat.setForeground(theme.comment);
    m_commentFormat.setFontItalic(true);
}

void EvoHighlighter::highlightBlock(const QString &text)
{
    static const QRegularExpression preprocessor(QStringLiteral("^\\s*#\\s*[a-z]+"));
    static const QRegularExpression label(QStringLiteral("^\\s*([A-Za-z_]\\w*):\\s*(->.*|//.*|/\\*.*)?$"));

    const int n = int(text.size());
    int depth = qMax(0, previousBlockState());
    int i = 0;

    if (depth == 0) {
        QRegularExpressionMatch m = preprocessor.match(text);
        if (m.hasMatch()) {
            setFormat(0, int(m.capturedEnd()), m_preprocFormat);
            i = int(m.capturedEnd());
        } else if ((m = label.match(text)).hasMatch()) {
            setFormat(int(m.capturedStart(1)), int(m.capturedLength(1)), m_labelFormat);
            i = int(m.capturedEnd(1));
        }
    }

    while (i < n) {
        const QChar c = text[i];
        const QChar next = i + 1 < n ? text[i + 1] : QChar();
        const int start = i;

        if (depth > 0 || (c == QLatin1Char('/') && next == QLatin1Char('*'))) {
            while (i < n) {
                if (text[i] == QLatin1Char('/') && i + 1 < n && text[i + 1] == QLatin1Char('*')) {
                    ++depth;
                    i += 2;
                } else if (text[i] == QLatin1Char('*') && i + 1 < n && text[i + 1] == QLatin1Char('/')) {
                    --depth;
                    i += 2;
                    if (depth == 0)
                        break;
                } else {
                    ++i;
                }
            }
            setFormat(start, i - start, m_commentFormat);
        } else if ((c == QLatin1Char('-') && next == QLatin1Char('>'))
                   || (c == QLatin1Char('/') && next == QLatin1Char('/'))) {
            setFormat(i, n - i, m_commentFormat);
            i = n;
        } else if (c == QLatin1Char('\'') || c == QLatin1Char('"')) {
            ++i;
            while (i < n && text[i] != c)
                i += text[i] == QLatin1Char('\\') ? 2 : 1;
            i = qMin(i + 1, n);
            setFormat(start, i - start, m_stringFormat);
        } else if (c == QLatin1Char('$') && isHex(next)) {
            ++i;
            while (i < n && isHex(text[i]))
                ++i;
            setFormat(start, i - start, m_numberFormat);
        } else if (c == QLatin1Char('%') && (next == QLatin1Char('0') || next == QLatin1Char('1'))) {
            ++i;
            while (i < n && (text[i] == QLatin1Char('0') || text[i] == QLatin1Char('1')))
                ++i;
            setFormat(start, i - start, m_numberFormat);
        } else if (c.isDigit()) {
            while (i < n && (text[i].isDigit()
                             || (text[i] == QLatin1Char('.') && i + 1 < n && text[i + 1].isDigit())))
                ++i;
            setFormat(start, i - start, m_numberFormat);
        } else if (isIdent(c)) {
            while (i < n && isIdent(text[i]))
                ++i;
            const QString word = text.mid(start, i - start);
            if (m_keywords.contains(word))
                setFormat(start, i - start, m_keywordFormat);
            else if (m_functions.contains(word))
                setFormat(start, i - start, m_functionFormat);
        } else {
            ++i;
        }
    }
    setCurrentBlockState(depth);
}

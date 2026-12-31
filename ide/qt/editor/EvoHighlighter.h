#pragma once

#include "EditorTheme.h"

#include <QSet>
#include <QString>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>

// Amiga E highlighter, with the keywords and built-in functions of E-VO
// from core's tables. A small scanner rather than a list of patterns: E's
// block comments nest and its strings, character constants and comments
// contain each other's delimiters, so what a character means depends on
// everything before it on the line.
class EvoHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit EvoHighlighter(QTextDocument *parent, const EditorTheme &theme);

protected:
    // The block state is the depth of the open block comments.
    void highlightBlock(const QString &text) override;

private:
    QSet<QString> m_keywords;
    QSet<QString> m_functions;
    QTextCharFormat m_keywordFormat;
    QTextCharFormat m_functionFormat;
    QTextCharFormat m_labelFormat;
    QTextCharFormat m_numberFormat;
    QTextCharFormat m_preprocFormat;
    QTextCharFormat m_stringFormat;
    QTextCharFormat m_commentFormat;
};

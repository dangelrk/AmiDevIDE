#pragma once

#include <QString>

// Resolves the fixed, per-OS toolchain paths under a toolchain root
// (verified ground truth: bin/{vc,vasmm68k_mot,vlink}, targets/m68k-amigaos).
class ToolchainConfig {
public:
    // aceRoot: ACE BASIC outside the toolchain, empty = inside it.
    explicit ToolchainConfig(const QString &root, const QString &aceRoot = QString());

    QString root() const { return m_root; }
    QString aceRoot() const { return m_aceRoot; }

    // E-VO's own directory, empty = sdk/EVO below root(), and the vamos
    // that runs it here, empty = from the path. Only for E-VO projects.
    void setEvo(const QString &evoRoot, const QString &vamosProgram)
    {
        m_evoRoot = evoRoot;
        m_vamosProgram = vamosProgram;
    }
    QString evoRoot() const { return m_evoRoot; }
    QString vamosProgram() const { return m_vamosProgram; }
    QString exeSuffix() const;

    QString vcPath() const;
    QString vbccm68kPath() const;
    QString vasmPath() const;
    QString vlinkPath() const;

    QString vbccIncludeDir() const { return m_root + QStringLiteral("/targets/m68k-amigaos/include"); }
    QString vbccLibDir() const { return m_root + QStringLiteral("/targets/m68k-amigaos/lib"); }

private:
    QString m_root;
    QString m_aceRoot;
    QString m_evoRoot;
    QString m_vamosProgram;
};

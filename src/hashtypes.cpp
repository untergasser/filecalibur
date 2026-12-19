/****************************************************************************
**
**  (c) Copyright 2014 by Dr. Andreas Untergasser
**      All rights reserved.
**
**  This file is part of Filecalibur.
**
**  Filecalibur is free software: you can redistribute it and/or modify
**  it under the terms of the GNU General Public License as published by
**  the Free Software Foundation, either version 3 of the License, or
**  (at your option) any later version.
**
**  Filecalibur is distributed in the hope that it will be useful,
**  but WITHOUT ANY WARRANTY; without even the implied warranty of
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**  GNU General Public License for more details.
**
**  You should have received a copy of the GNU General Public License
**  along with Filecalibur.  If not, see <http://www.gnu.org/licenses/>.
**
****************************************************************************/

#include "hashtypes.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

const QList<HashType> &knownHashes()
{
    static const QList<HashType> hashes = {
        {"md5", "MD5", 32, true, "md5"},
        {"sha1", "SHA1", 40, true, "sha1"},
        {"sha256", "SHA256", 64, true, "sha-256"},
        {"tiger", "TIGER", 48, true, "tiger"},
        {"whirlpool", "WHIRLPOOL", 128, true, "whirlpool"},
        {"sha224", "SHA224", 56, false, "sha-224"},
        {"sha384", "SHA384", 96, false, "sha-384"},
        {"sha512", "SHA512", 128, false, "sha-512"},
        {"sha3-224", "SHA3-224", 56, false, "sha3-224"},
        {"sha3-256", "SHA3-256", 64, false, "sha3-256"},
        {"sha3-384", "SHA3-384", 96, false, "sha3-384"},
        {"sha3-512", "SHA3-512", 128, false, "sha3-512"},
        {"blake2s", "BLAKE2s", 64, false, "blake2s"},
        {"blake2b", "BLAKE2b", 128, false, "blake2b"},
        {"blake3", "BLAKE3", 64, false, "blake3"},
        {"ripemd160", "RIPEMD-160", 40, false, "ripemd160"},
        {"tth", "TTH", 48, false, "tth"},
        {"ed2k", "ED2K", 32, false, "ed2k"},
        {"aich", "AICH", 40, false, "aich"},
        {"md4", "MD4", 32, false, "md4"},
        {"has160", "HAS-160", 40, false, "has160"},
        {"gost12-256", "GOST12-256", 64, false, "gost12-256"},
        {"gost12-512", "GOST12-512", 128, false, "gost12-512"},
        {"gost94", "GOST94", 64, false, "gost94"},
        {"gost94-cryptopro", "GOST94-CryptoPro", 64, false, "gost94-cryptopro"},
        {"edon-r256", "EDON-R256", 64, false, "edon-r256"},
        {"edon-r512", "EDON-R512", 128, false, "edon-r512"},
        {"snefru128", "SNEFRU-128", 32, false, "snefru128"},
        {"snefru256", "SNEFRU-256", 64, false, "snefru256"}
    };
    return hashes;
}

int hashLength(QByteArray name)
{
    for (const HashType &hash : knownHashes()) {
        if (hash.name.toLatin1() == name) {
            return hash.length;
        }
    }
    return 0;
}

QString hashLabel(QString name)
{
    for (const HashType &hash : knownHashes()) {
        if (hash.name == name) {
            return hash.label;
        }
    }
    return name.toUpper();
}

QString hashLabels(QStringList names)
{
    QStringList labels;
    for (const QString &name : names) {
        labels << hashLabel(name);
    }
    return labels.join(", ");
}

QStringList selectedHashes()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    QStringList saved = settings.value("hashes", "md5,sha1").toString().split(",");
    QStringList names;
    for (const HashType &hash : knownHashes()) {
        if (saved.contains(hash.name) == true) {
            names << hash.name;
        }
    }
    return names;
}

void saveSelectedHashes(QStringList names)
{
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("hashes", names.join(","));
}

QString HashProgram::label(QString program)
{
    if (program == "rhash") {
        return "RHash";
    }
    return "hashDeep";
}

QString HashProgram::path(QString program)
{
    QSettings settings("A. Untergasser", "Filecalibur");
    QString saved = settings.value(program).toString();
    if (saved.isEmpty() == false) {
        return saved;
    }
#ifdef Q_OS_WIN
    return "C:\\Program Files\\filecalibur\\" + program + "\\" + program + ".exe";
#else
    return program;
#endif
}

bool HashProgram::isInstalled(QString program)
{
    return QStandardPaths::findExecutable(path(program)).isEmpty() == false;
}

bool HashProgram::knowsHash(QString program, QString hash)
{
    for (const HashType &known : knownHashes()) {
        if (known.name == hash) {
            return (program == "rhash") or (known.isInHashdeep == true);
        }
    }
    return false;
}

QString HashProgram::choose(QString wanted, QStringList hashes, bool recursive, QString *problem)
{
    QStringList unknownHashes;
    for (const QString &hash : hashes) {
        if (knowsHash("hashdeep", hash) == false) {
            unknownHashes << hash;
        }
    }
    if (wanted == "rhash") {
        return "rhash";
    }
    if (wanted == "hashdeep") {
        if (unknownHashes.isEmpty() == false) {
            *problem = tr("hashDeep cannot calculate %1. Select RHash or other hashes.").arg(hashLabels(unknownHashes));
            return "";
        }
        if (recursive == false) {
            *problem = tr("hashDeep cannot leave out the subdirectories. Select RHash or include the subdirectories.");
            return "";
        }
        return "hashdeep";
    }

    if ((unknownHashes.isEmpty() == true) and (recursive == true) and (isInstalled("hashdeep") == true)) {
        return "hashdeep";
    }
    if (isInstalled("rhash") == true) {
        return "rhash";
    }
    if (isInstalled("hashdeep") == true) {
        if (unknownHashes.isEmpty() == false) {
            *problem = tr("hashDeep cannot calculate %1, and RHash was not found. Install RHash or select other hashes.").arg(hashLabels(unknownHashes));
        } else {
            *problem = tr("hashDeep cannot leave out the subdirectories, and RHash was not found. Install RHash or include the subdirectories.");
        }
        return "";
    }
    *problem = tr("Neither hashDeep nor RHash was found. Enter the path of one of them in the settings.");
    return "";
}

QStringList HashProgram::arguments(QString program, QStringList hashes, QString folder, bool recursive, bool relativePath)
{
    if ((program == "rhash") and (relativePath == false)) {
        // hashdeep writes the full path on its own, RHash writes it as it is given here
        folder = QDir::cleanPath(QDir::current().absoluteFilePath(folder));
    }
    bool isFolder = QFileInfo(folder).isDir();
#ifdef Q_OS_WIN
    if ((QFileInfo(folder).isSymbolicLink() == true) or (QFileInfo(folder).isJunction() == true)) {
        folder = QFileInfo(folder).canonicalFilePath();
    }
#else
    if ((isFolder == true) and (folder.endsWith("/") == false)) {
        // With the slash the chosen folder itself can be a link, RHash would give an empty list without a message
        folder.append("/");
    }
#endif

    QStringList command;
    if (program == "rhash") {
        command << "-r";
        if ((recursive == false) and (isFolder == true)) {
            // Only the files directly in the folder
            command << "--max-depth=1";
        }
        // The same lines as in the lists of hashdeep
        QString format = "%s";
        for (const HashType &hash : knownHashes()) {
            if (hashes.contains(hash.name) == true) {
                format.append(",%x{" + hash.nameInRhash + "}");
            }
        }
        format.append(",%p\\n");
        command << "-p" << format;
#ifdef Q_OS_WIN
        command << "--utf8";
#endif
        command << QDir::toNativeSeparators(folder);
        return command;
    }

    if (recursive == true) {
        command << "-r";
    }
    if (relativePath == true) {
        command << "-l";
    }
#ifndef Q_OS_WIN
    // Only real files, as hashdeep does on Windows. Behind a link the same file
    // would be listed twice and look like a duplicate that can be deleted.
    command << "-o" << "f";
#endif
    command << "-c" << hashes.join(",");
    command << folder;
    return command;
}

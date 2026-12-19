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

#ifndef HASHTYPES_H
#define HASHTYPES_H

#include <QByteArray>
#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>

struct HashType
{
    // The name of the column in the lists, for the five hashes of hashdeep it is the one of hashdeep
    QString name;
    QString label;
    // Of the text with hexadecimal digits
    int length;
    bool isInHashdeep;
    QString nameInRhash;
};

// CRC32 and BTIH of RHash are missing on purpose. CRC32 is so short that different files can have
// the same one, and BTIH also depends on the name of the file.
const QList<HashType> &knownHashes();
// 0 if the hash is not known
int hashLength(QByteArray name);
QString hashLabel(QString name);
QString hashLabels(QStringList names);

// The hashes the user wants to calculate, in the order of knownHashes()
QStringList selectedHashes();
void saveSelectedHashes(QStringList names);

// The programs that calculate the hashes: "hashdeep" or "rhash"
class HashProgram
{
    Q_DECLARE_TR_FUNCTIONS(HashProgram)

public:
    static QString label(QString program);
    // From the settings
    static QString path(QString program);
    static bool isInstalled(QString program);
    static bool knowsHash(QString program, QString hash);
    // For "fastest" hashdeep is used if possible, because it uses all processor cores, otherwise
    // RHash calculates all. Without subdirectories hashdeep does not calculate anything.
    // Returns an empty text if it is not possible, with the reason.
    static QString choose(QString wanted, QStringList hashes, bool recursive, QString *problem);
    static QStringList arguments(QString program, QStringList hashes, QString folder, bool recursive, bool relativePath);
};

#endif // HASHTYPES_H

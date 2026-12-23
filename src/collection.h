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

#ifndef COLLECTION_H
#define COLLECTION_H

#include <QByteArray>
#include <QByteArrayList>
#include <QCoreApplication>
#include <QFile>
#include <QSaveFile>
#include <QString>
#include <QStringList>

// Files may be deleted based on the hashdeep lists (collections). All lists are
// read and written here, so that no entry gets lost or changed unnoticed.

// Refuses a list with a damaged line as a whole instead of guessing what was meant
class CollectionReader
{
    Q_DECLARE_TR_FUNCTIONS(CollectionReader)

public:
    CollectionReader();

    bool open(QString fileName);
    // Returns false at the end of the list and after an error
    bool readLine();
    QString errorText() const;

    QByteArray titleLine() const;
    QByteArray columnLine() const;
    bool hasHash(QString type) const;
    QStringList hashNames() const;

    // The current line without its line end
    QByteArray line() const;
    int currentLineNumber() const;
    bool isComment() const;

    // Only for entries, not for comments
    qint64 fileSize() const;
    QByteArray hash(QString type) const;
    QByteArray path() const;
    QByteArray beforePath() const;

private:
    bool readRawLine();
    bool checkEntry();
    bool fail(QString text);

    QFile file;
    QString problem;
    bool windowsLineEnds;
    int lineNumber;

    QByteArray title;
    QByteArray columnNames;
    QByteArrayList columns;
    QList<int> columnLengths;

    QByteArray current;
    QByteArrayList fields;
    QByteArray entryPath;
    qint64 entrySize;
};

// Replaces the file only if the input was read completely and everything was written
class CollectionWriter
{
    Q_DECLARE_TR_FUNCTIONS(CollectionWriter)

public:
    bool open(QString fileName, const CollectionReader &input);
    void writeLine(QByteArray line);
    // Writes everything to the disk, but does not replace the file yet
    bool flush();
    bool finish(const CollectionReader &input);
    QString errorText() const;

private:
    QSaveFile file;
    QString problem;
};

// The text of a line for the screen, and a text of the user in the encoding of the list
QString collectionText(QByteArray bytes);
QByteArray collectionBytes(QString text, QByteArray example);

// The ## lines of a list with the files to keep or to delete, without them both look the same.
// Deleting warns of a list to keep. Saved lists contain these texts, so they must not change.
QByteArray keepListLine();
QByteArray deleteListLine();
bool isPurposeLine(QByteArray line);

// True for the folder "foo" and everything in it, but not for "foobar". On Windows case and kind
// of slash do not matter.
bool isBelowPath(QByteArray path, QByteArray folder);

bool isWindowsPath(QByteArray path);
// Equal for two paths that mean the same file on Windows, where case and kind of slash do not matter
QByteArray comparablePath(QByteArray path);
bool isFullPath(QByteArray path);

// How the paths of a list are written. If two lists differ in this, the same file
// has different paths in them and they cannot be compared by path.
class PathStyle
{
public:
    PathStyle();
    void add(QByteArray path);
    bool fitsTo(const PathStyle &other) const;

private:
    bool hasFull;
    bool hasRelative;
    bool hasSlash;
    bool hasBackslash;
};

bool isSameFile(QString first, QString second);

// True for everything in the trash of Windows, Linux, Mac or a network drive (NAS)
bool isInTrash(QByteArray path);

#endif // COLLECTION_H

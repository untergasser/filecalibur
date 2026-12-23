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

#include "collection.h"
#include "hashtypes.h"

#include <QFileInfo>

static bool isNumber(QByteArray value)
{
    for (char sign : value) {
        if ((sign < '0') or (sign > '9')) {
            return false;
        }
    }
    return value.isEmpty() == false;
}

// The length is 0 for hashes that are not known
static bool isHash(QByteArray value, int length)
{
    if (value.isEmpty() == true) {
        return false;
    }
    if ((length != 0) and (value.size() != length)) {
        return false;
    }
    for (char sign : value) {
        bool isDigit = (sign >= '0') and (sign <= '9');
        bool isLetter = ((sign >= 'a') and (sign <= 'f')) or ((sign >= 'A') and (sign <= 'F'));
        if ((isDigit == false) and (isLetter == false)) {
            return false;
        }
    }
    return true;
}

CollectionReader::CollectionReader()
{
    windowsLineEnds = false;
    lineNumber = 0;
    entrySize = 0;
}

bool CollectionReader::fail(QString text)
{
    problem = text;
    file.close();
    return false;
}

bool CollectionReader::open(QString fileName)
{
    file.setFileName(fileName);
    if (file.open(QIODevice::ReadOnly) == false) {
        return fail(tr("Error opening file: %1 (%2)").arg(fileName, file.errorString()));
    }

    if (readRawLine() == true) {
        // The first line shows how all lines end, a \r can also be part of a file name
        if (current.endsWith("\r") == true) {
            windowsLineEnds = true;
            current.chop(1);
        }
        title = current;
    }
    if (title.startsWith("%%%% HASHDEEP-") == false) {
        return fail(tr("This is not a hashDeep list: %1").arg(fileName));
    }

    if (readRawLine() == true) {
        columnNames = current;
    }
    columns = columnNames.mid(5).split(',');
    if ((columnNames.startsWith("%%%% size,") == false) or (columns.size() < 3) or (columns.last() != "filename")) {
        return fail(tr("This is not a hashDeep list: %1").arg(fileName));
    }
    for (const QByteArray &column : columns) {
        columnLengths << hashLength(column);
    }
    return true;
}

bool CollectionReader::readRawLine()
{
    if ((file.isOpen() == false) or (file.atEnd() == true)) {
        file.close();
        return false;
    }
    current = file.readLine();
    lineNumber++;
    if (file.error() != QFileDevice::NoError) {
        return fail(tr("Error reading file: %1 (%2)").arg(file.fileName(), file.errorString()));
    }
    if (current.endsWith("\n") == false) {
        return fail(tr("The last line is incomplete, the list may be cut off: %1").arg(file.fileName()));
    }
    current.chop(1);
    if ((windowsLineEnds == true) and (current.endsWith("\r") == true)) {
        current.chop(1);
    }
    // The line comes with a read buffer of several kilobytes, that is too much for saved lines
    current.squeeze();
    return true;
}

bool CollectionReader::readLine()
{
    if ((problem.isEmpty() == false) or (readRawLine() == false)) {
        return false;
    }
    if (isComment() == true) {
        return true;
    }
    if (checkEntry() == false) {
        return fail(tr("Line %1 is damaged or belongs to a file name with a line break: %2")
                    .arg(QString::number(lineNumber), file.fileName()));
    }
    return true;
}

bool CollectionReader::checkEntry()
{
    fields.clear();
    int start = 0;
    // The file name is the last column and can contain commas itself
    for (int i = 1; i < columns.size(); i++) {
        int comma = current.indexOf(',', start);
        if (comma < 0) {
            return false;
        }
        fields << current.mid(start, comma - start);
        start = comma + 1;
    }
    entryPath = current.mid(start);

    bool isInRange = false;
    entrySize = fields.first().toLongLong(&isInRange);
    if ((isNumber(fields.first()) == false) or (isInRange == false)) {
        return false;
    }
    // No file name contains a zero byte, it would cut off the name
    if ((entryPath.isEmpty() == true) or (entryPath.contains('\0') == true)) {
        return false;
    }
    // No name on Windows contains a \r, it comes from a list with mixed line ends. The file would
    // look like a duplicate of itself. On Linux and Mac it can belong to the name.
    bool isRelativeOfWindows = (entryPath.contains('\\') == true) and (entryPath.contains('/') == false);
    if ((isWindowsPath(entryPath) == true) or (isRelativeOfWindows == true)) {
        if (entryPath.contains('\r') == true) {
            return false;
        }
    }
    for (int i = 1; i < fields.size(); i++) {
        if (isHash(fields.at(i), columnLengths.at(i)) == false) {
            return false;
        }
    }
    return true;
}

QString CollectionReader::errorText() const
{
    return problem;
}

QByteArray CollectionReader::titleLine() const
{
    return title;
}

QByteArray CollectionReader::columnLine() const
{
    return columnNames;
}

bool CollectionReader::hasHash(QString type) const
{
    return columns.indexOf(type.toLatin1()) > 0;
}

QStringList CollectionReader::hashNames() const
{
    QStringList names;
    for (int i = 1; i < columns.size() - 1; i++) {
        names << QString::fromLatin1(columns.at(i));
    }
    return names;
}

QByteArray CollectionReader::line() const
{
    return current;
}

int CollectionReader::currentLineNumber() const
{
    return lineNumber;
}

bool CollectionReader::isComment() const
{
    return current.startsWith("#");
}

qint64 CollectionReader::fileSize() const
{
    return entrySize;
}

QByteArray CollectionReader::hash(QString type) const
{
    return fields.value(columns.indexOf(type.toLatin1())).toLower();
}

QByteArray CollectionReader::path() const
{
    return entryPath;
}

QByteArray CollectionReader::beforePath() const
{
    return current.left(current.size() - entryPath.size());
}

bool CollectionWriter::open(QString fileName, const CollectionReader &input)
{
    file.setFileName(fileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text) == false) {
        problem = tr("Error opening file for writing: %1 (%2)").arg(fileName, file.errorString());
        return false;
    }
    writeLine(input.titleLine());
    writeLine(input.columnLine());
    return true;
}

void CollectionWriter::writeLine(QByteArray line)
{
    if (problem.isEmpty() == true) {
        // Errors are remembered by the file and reported in finish()
        file.write(line + "\n");
    }
}

bool CollectionWriter::flush()
{
    if ((problem.isEmpty() == true) and (file.flush() == false)) {
        problem = tr("Error writing file, the result was not saved: %1 (%2)").arg(file.fileName(), file.errorString());
    }
    return problem.isEmpty();
}

bool CollectionWriter::finish(const CollectionReader &input)
{
    if (input.errorText().isEmpty() == false) {
        problem = input.errorText();
    }
    if ((problem.isEmpty() == true) and (file.commit() == false)) {
        problem = tr("Error writing file, the result was not saved: %1 (%2)").arg(file.fileName(), file.errorString());
    }
    return problem.isEmpty();
}

QString CollectionWriter::errorText() const
{
    return problem;
}

static bool isUtf8(QByteArray bytes)
{
    return QString::fromUtf8(bytes).toUtf8() == bytes;
}

QString collectionText(QByteArray bytes)
{
    // Hashdeep writes UTF-8 on all systems, only other or older lists can differ
    if (isUtf8(bytes) == true) {
        return QString::fromUtf8(bytes);
    }
    return QString::fromLocal8Bit(bytes);
}

QByteArray collectionBytes(QString text, QByteArray example)
{
    if (isUtf8(example) == true) {
        return text.toUtf8();
    }
    return text.toLocal8Bit();
}

QByteArray keepListLine()
{
    return "## Filecalibur: files to keep";
}

QByteArray deleteListLine()
{
    return "## Filecalibur: files to delete";
}

bool isPurposeLine(QByteArray line)
{
    return (line == keepListLine()) or (line == deleteListLine());
}

bool isBelowPath(QByteArray path, QByteArray folder)
{
    path = comparablePath(path);
    folder = comparablePath(folder);
    if (path.startsWith(folder) == false) {
        return false;
    }
    if ((folder.endsWith("/") == true) or (folder.endsWith("\\") == true)) {
        return true;
    }
    if (path.size() == folder.size()) {
        return true;
    }
    char next = path.at(folder.size());
    return (next == '/') or (next == '\\');
}

bool isWindowsPath(QByteArray path)
{
    if (path.startsWith("\\\\") == true) {
        return true;
    }
    return (path.size() > 1) and (path.at(1) == ':');
}

QByteArray comparablePath(QByteArray path)
{
    if (isWindowsPath(path) == true) {
        return path.toLower().replace('\\', '/');
    }
    return path;
}

bool isFullPath(QByteArray path)
{
    return (path.startsWith("/") == true) or (isWindowsPath(path) == true);
}

PathStyle::PathStyle()
{
    hasFull = false;
    hasRelative = false;
    hasSlash = false;
    hasBackslash = false;
}

void PathStyle::add(QByteArray path)
{
    if ((isFullPath(path) == true) or (path.startsWith("\\") == true)) {
        hasFull = true;
    } else {
        hasRelative = true;
    }
    if (isWindowsPath(path) == true) {
        // Here comparablePath() takes care of the slashes
        return;
    }
    if (path.contains('/') == true) {
        hasSlash = true;
    }
    if (path.contains('\\') == true) {
        hasBackslash = true;
    }
}

bool PathStyle::fitsTo(const PathStyle &other) const
{
    if ((hasFull == true) and (other.hasRelative == true)) {
        return false;
    }
    if ((hasRelative == true) and (other.hasFull == true)) {
        return false;
    }
    // On Linux a name can contain a backslash, but such a list has slashes as well
    bool onlySlash = (hasSlash == true) and (hasBackslash == false);
    bool onlyBackslash = (hasBackslash == true) and (hasSlash == false);
    bool otherOnlySlash = (other.hasSlash == true) and (other.hasBackslash == false);
    bool otherOnlyBackslash = (other.hasBackslash == true) and (other.hasSlash == false);
    if ((onlySlash == true) and (otherOnlyBackslash == true)) {
        return false;
    }
    if ((onlyBackslash == true) and (otherOnlySlash == true)) {
        return false;
    }
    return true;
}

bool isSameFile(QString first, QString second)
{
    QString realFirst = QFileInfo(first).canonicalFilePath();
    QString realSecond = QFileInfo(second).canonicalFilePath();
    return (realFirst.isEmpty() == false) and (realFirst == realSecond);
}

bool isInTrash(QByteArray path)
{
    // A relative path can start with the trash
    path = "/" + path.toLower().replace('\\', '/');
    if ((path.contains("/$recycle.bin/") == true) or (path.contains("/.local/share/trash/") == true)) {
        return true;
    }
    if ((path.contains("/.trash/") == true) or (path.contains("/.trashes/") == true)) {
        return true;
    }
    // On network drives, for example of Synology, QNAP or Samba
    if ((path.contains("/#recycle/") == true) or (path.contains("/@recycle/") == true) or (path.contains("/.recycle/") == true)) {
        return true;
    }
    // On other drives of Linux it has the number of the user, like .Trash-1000
    int start = path.indexOf("/.trash-");
    while (start >= 0) {
        int end = start + 8;
        while ((end < path.size()) and (path.at(end) >= '0') and (path.at(end) <= '9')) {
            end++;
        }
        if ((end > start + 8) and (end < path.size()) and (path.at(end) == '/')) {
            return true;
        }
        start = path.indexOf("/.trash-", end);
    }
    return false;
}

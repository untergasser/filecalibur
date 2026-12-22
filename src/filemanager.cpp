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

#include "filemanager.h"

#include <QPair>
#include <algorithm>

FileManager::FileManager()
{
    hasSecond = false;
}

QString FileManager::errorText() const
{
    return problem;
}

QStringList FileManager::hashNames() const
{
    return first.hashNames();
}

bool FileManager::read(QString firstName, State firstState, QString secondName, QString hashType,
                       const PathConflicts &conflicts)
{
    hashToUse = hashType;
    if (first.open(firstName) == false) {
        problem = first.errorText();
        return false;
    }
    if (first.hasHash(hashType) == false) {
        problem = tr("The selected hash does not exist in the list: ") + firstName;
        return false;
    }
    hasSecond = (secondName.isEmpty() == false);
    if (hasSecond == true) {
        if (isSameFile(firstName, secondName) == true) {
            problem = tr("Both lists are the same file.");
            return false;
        }
        if (second.open(secondName) == false) {
            problem = second.errorText();
            return false;
        }
        if (first.columnLine() != second.columnLine()) {
            problem = tr("Lists with different hash types cannot be used together.");
            return false;
        }
    }

    QHash<QByteArray, int> contents;
    QHash<QByteArray, int> fileOfPath;
    PathStyle firstStyle;
    if (readList(first, firstState, conflicts, contents, fileOfPath, firstStyle) == false) {
        return false;
    }
    if (hasSecond == true) {
        State secondState = Minus;
        if (firstState == Minus) {
            secondState = Plus;
        }
        PathStyle secondStyle;
        if (readList(second, secondState, conflicts, contents, fileOfPath, secondStyle) == false) {
            return false;
        }
        if (firstStyle.fitsTo(secondStyle) == false) {
            // The same file would be listed with two paths and look like its own copy
            problem = tr("The paths in both lists are written differently (full or relative, / or \\). Adapt them with Modify Path first.");
            return false;
        }
    }
    buildContents(contents.size());
    buildFolders();
    return true;
}

bool FileManager::readList(CollectionReader &input, State listState, const PathConflicts &conflicts,
                           QHash<QByteArray, int> &contents, QHash<QByteArray, int> &fileOfPath, PathStyle &style)
{
    while (input.readLine() == true) {
        if ((input.isComment() == false) and (conflicts.isOutdated(input) == true)) {
            continue;
        }
        lines << input.line();
        if (input.isComment() == true) {
            fileOfLine << -1;
            continue;
        }
        style.add(input.path());
        QByteArray contentKey = QByteArray::number(input.fileSize()) + "," + input.hash(hashToUse);
        int content = contents.value(contentKey, contents.size());
        contents.insert(contentKey, content);

        // The same file listed twice is no copy of itself
        QByteArray pathKey = comparablePath(input.path());
        int known = fileOfPath.value(pathKey, -1);
        if (known >= 0) {
            fileOfLine << known;
            if (files.at(known).content != content) {
                files[known].uncertain = true;
            }
            if (listState == Plus) {
                files[known].state = Plus;
            }
            continue;
        }
        File file;
        file.line = lines.size() - 1;
        file.pathStart = input.beforePath().size();
        file.content = content;
        file.size = input.fileSize();
        file.state = listState;
        files << file;
        fileOfPath.insert(pathKey, files.size() - 1);
        fileOfLine << files.size() - 1;
    }
    if (input.errorText().isEmpty() == false) {
        problem = input.errorText();
        return false;
    }
    return true;
}

QByteArray FileManager::pathOf(int file) const
{
    return lines.at(files.at(file).line).mid(files.at(file).pathStart);
}

static void sortByKey(QList<int> &numbers, const QByteArrayList &keys)
{
    QList<QPair<QByteArray, int>> keyed;
    keyed.reserve(numbers.size());
    for (int i = 0; i < numbers.size(); i++) {
        keyed << qMakePair(keys.at(i), numbers.at(i));
    }
    std::sort(keyed.begin(), keyed.end());
    for (int i = 0; i < numbers.size(); i++) {
        numbers[i] = keyed.at(i).second;
    }
}

void FileManager::sortByPath(QList<int> &chosen) const
{
    QByteArrayList keys;
    keys.reserve(chosen.size());
    for (int file : chosen) {
        keys << comparablePath(pathOf(file));
    }
    sortByKey(chosen, keys);
}

void FileManager::buildContents(int contentCount)
{
    // Empty files and a path with two contents are no copies of anything
    for (File &file : files) {
        if ((file.size == 0) or (file.uncertain == true)) {
            file.content = contentCount;
            contentCount++;
        }
    }
    contentFiles.clear();
    contentFiles.resize(contentCount);
    plusCopies.fill(0, contentCount);
    for (int i = 0; i < files.size(); i++) {
        contentFiles[files.at(i).content] << i;
        if (files.at(i).state == Plus) {
            plusCopies[files.at(i).content]++;
        }
    }
    for (int i = 0; i < files.size(); i++) {
        files[i].color = colorFor(i);
    }
}

int FileManager::childFolder(int parent, QByteArray key, QByteArray name)
{
    int known = folderOfKey.value(key, -1);
    if (known >= 0) {
        return known;
    }
    Folder folder;
    folder.key = key;
    folder.name = name;
    folder.parent = parent;
    folders << folder;
    int number = folders.size() - 1;
    folders[parent].folders << number;
    folderOfKey.insert(key, number);
    return number;
}

void FileManager::buildFolders()
{
    // Relative paths of Windows have only backslashes. With slashes in the list a backslash
    // is part of a name on Linux.
    bool hasSlash = false;
    for (int i = 0; i < files.size(); i++) {
        QByteArray path = pathOf(i);
        if ((isWindowsPath(path) == false) and (path.contains('/') == true)) {
            hasSlash = true;
            break;
        }
    }

    folders.clear();
    folderOfKey.clear();
    folders << Folder();
    QByteArrayList nameKeys;
    for (int i = 0; i < files.size(); i++) {
        QByteArray path = pathOf(i);
        QByteArray key = comparablePath(path);
        QByteArray shown = path;
        if ((isWindowsPath(path) == true) or (hasSlash == false)) {
            key.replace('\\', '/');
            shown.replace('\\', '/');
        }
        // Both differ only in upper and lower case, so the parts are at the same places
        QByteArrayList keyParts = key.split('/');
        QByteArrayList shownParts = shown.split('/');
        int folder = 0;
        int start = 0;
        QByteArray folderKey;
        if ((key.startsWith("//") == true) and (keyParts.size() > 3)) {
            // A server of Windows, \\server is the top folder
            folderKey = "//" + keyParts.at(2);
            folder = childFolder(0, folderKey, path.left(folderKey.size()));
            start = 3;
        } else if (key.startsWith('/') == true) {
            folderKey = "/";
            folder = childFolder(0, folderKey, path.left(1));
            start = 1;
        }
        for (int part = start; part < keyParts.size() - 1; part++) {
            if ((folderKey.isEmpty() == false) and (folderKey != "/")) {
                folderKey += "/";
            }
            folderKey += keyParts.at(part);
            folder = childFolder(folder, folderKey, shownParts.at(part));
        }
        files[i].folder = folder;
        files[i].name = shownParts.last();
        nameKeys << keyParts.last();
    }

    for (int i = 0; i < files.size(); i++) {
        int number = files.at(i).folder;
        folders[number].files << i;
        folders[number].size += files.at(i).size;
        folders[number].filesBelow++;
        folders[number].colors[files.at(i).color]++;
        if (hasCopies(i) == true) {
            folders[number].copiesBelow++;
        }
    }
    // A folder is always added after the folder above it
    for (int number = folders.size() - 1; number > 0; number--) {
        int parent = folders.at(number).parent;
        folders[parent].size += folders.at(number).size;
        folders[parent].filesBelow += folders.at(number).filesBelow;
        folders[parent].copiesBelow += folders.at(number).copiesBelow;
        for (int color = 0; color < 4; color++) {
            folders[parent].colors[color] += folders.at(number).colors[color];
        }
    }

    for (int number = 0; number < folders.size(); number++) {
        QByteArrayList folderKeys;
        for (int inside : folders.at(number).folders) {
            folderKeys << folders.at(inside).key;
        }
        sortByKey(folders[number].folders, folderKeys);
        QByteArrayList fileKeys;
        for (int file : folders.at(number).files) {
            fileKeys << nameKeys.at(file);
        }
        sortByKey(folders[number].files, fileKeys);

        int row = 0;
        for (int inside : folders.at(number).folders) {
            folders[inside].row = row;
            row++;
        }
        for (int file : folders.at(number).files) {
            files[file].row = row;
            row++;
        }
    }
}

int FileManager::fileCount() const
{
    return files.size();
}

FileManager::State FileManager::state(int file) const
{
    return files.at(file).state;
}

FileManager::Color FileManager::color(int file) const
{
    return files.at(file).color;
}

qint64 FileManager::size(int file) const
{
    return files.at(file).size;
}

QByteArray FileManager::hash(int file, int column) const
{
    // The size comes first, and the field after the last comma is empty
    QByteArrayList fields = lines.at(files.at(file).line).left(files.at(file).pathStart).split(',');
    if (column + 1 >= fields.size()) {
        return QByteArray();
    }
    return fields.at(column + 1);
}

QString FileManager::pathText(int file) const
{
    return collectionText(pathOf(file));
}

QString FileManager::nameText(int file) const
{
    return collectionText(files.at(file).name);
}

int FileManager::number(int file) const
{
    return file + 1;
}

bool FileManager::hasCopies(int file) const
{
    return contentFiles.at(files.at(file).content).size() > 1;
}

QList<int> FileManager::copiesOf(int file) const
{
    QList<int> kept;
    QList<int> deleted;
    for (int other : contentFiles.at(files.at(file).content)) {
        if (other == file) {
            continue;
        }
        if (files.at(other).state == Plus) {
            kept << other;
        } else {
            deleted << other;
        }
    }
    sortByPath(kept);
    sortByPath(deleted);
    return kept + deleted;
}

QList<int> FileManager::order(Order kind) const
{
    QList<int> result;
    result.reserve(files.size());
    for (int i = 0; i < files.size(); i++) {
        result << i;
    }
    if (kind == InFiles) {
        return result;
    }
    sortByPath(result);
    if (kind == BySize) {
        // The largest files first, files of the same size by path
        std::stable_sort(result.begin(), result.end(), [this](int one, int other) {
            return files.at(one).size > files.at(other).size;
        });
    }
    return result;
}

int FileManager::folderCount() const
{
    return folders.size();
}

int FileManager::parentFolder(int folder) const
{
    return folders.at(folder).parent;
}

QList<int> FileManager::subfolders(int folder) const
{
    return folders.at(folder).folders;
}

QList<int> FileManager::filesIn(int folder) const
{
    return folders.at(folder).files;
}

int FileManager::folderOf(int file) const
{
    return files.at(file).folder;
}

int FileManager::rowOf(int file) const
{
    return files.at(file).row;
}

int FileManager::folderRow(int folder) const
{
    return folders.at(folder).row;
}

QString FileManager::folderName(int folder) const
{
    return collectionText(folders.at(folder).name);
}

qint64 FileManager::folderSize(int folder) const
{
    return folders.at(folder).size;
}

QList<int> FileManager::filesBelow(int folder) const
{
    QList<int> result;
    QList<int> open;
    open << folder;
    while (open.isEmpty() == false) {
        int current = open.takeLast();
        result += folders.at(current).files;
        open += folders.at(current).folders;
    }
    return result;
}

bool FileManager::hasCopiesBelow(int folder) const
{
    return folders.at(folder).copiesBelow > 0;
}

int FileManager::folderColor(int folder) const
{
    const Folder &current = folders.at(folder);
    if (current.filesBelow == 0) {
        return -1;
    }
    for (int color = 0; color < 4; color++) {
        if (current.colors[color] == current.filesBelow) {
            return color;
        }
    }
    return -1;
}

int FileManager::folderState(int folder) const
{
    const Folder &current = folders.at(folder);
    if (current.filesBelow == 0) {
        return -1;
    }
    int plus = current.colors[Green] + current.colors[Blue];
    int minus = current.colors[Grey] + current.colors[Red];
    if (plus == current.filesBelow) {
        return Plus;
    }
    if (minus == current.filesBelow) {
        return Minus;
    }
    return -1;
}

FileManager::Color FileManager::colorFor(int file) const
{
    int kept = plusCopies.at(files.at(file).content);
    if (files.at(file).state == Plus) {
        if (kept > 1) {
            return Blue;
        }
        return Green;
    }
    if (kept > 0) {
        return Grey;
    }
    return Red;
}

void FileManager::setColor(int file, Color wanted)
{
    Color before = files.at(file).color;
    if (before == wanted) {
        return;
    }
    files[file].color = wanted;
    int folder = files.at(file).folder;
    while (folder >= 0) {
        folders[folder].colors[before]--;
        folders[folder].colors[wanted]++;
        folder = folders.at(folder).parent;
    }
}

void FileManager::changeState(int file, State wanted, QList<Change> &step, QSet<int> &touched)
{
    if (files.at(file).state == wanted) {
        return;
    }
    Change change;
    change.file = file;
    change.before = files.at(file).state;
    step << change;
    int content = files.at(file).content;
    if (wanted == Plus) {
        plusCopies[content]++;
    } else {
        plusCopies[content]--;
    }
    files[file].state = wanted;
    touched.insert(content);
}

// A change of one file can change the color of all its copies
void FileManager::updateColors(const QSet<int> &touched)
{
    for (int content : touched) {
        for (int file : contentFiles.at(content)) {
            setColor(file, colorFor(file));
        }
    }
}

void FileManager::setState(const QList<int> &chosen, State wanted)
{
    QList<Change> step;
    QSet<int> touched;
    for (int file : chosen) {
        changeState(file, wanted, step, touched);
    }
    if (step.isEmpty() == false) {
        steps << step;
        updateColors(touched);
    }
}

void FileManager::keepAndDeleteCopies(const QList<int> &chosen)
{
    QList<Change> step;
    QSet<int> touched;
    QSet<int> isChosen(chosen.begin(), chosen.end());
    QSet<int> contents;
    for (int file : chosen) {
        changeState(file, Plus, step, touched);
        contents.insert(files.at(file).content);
    }
    for (int content : contents) {
        for (int other : contentFiles.at(content)) {
            if (isChosen.contains(other) == false) {
                changeState(other, Minus, step, touched);
            }
        }
    }
    if (step.isEmpty() == false) {
        steps << step;
        updateColors(touched);
    }
}

bool FileManager::canUndo() const
{
    return steps.isEmpty() == false;
}

QList<int> FileManager::undo()
{
    QList<int> changed;
    if (steps.isEmpty() == true) {
        return changed;
    }
    QList<Change> step = steps.takeLast();
    QSet<int> touched;
    for (int i = step.size() - 1; i >= 0; i--) {
        int file = step.at(i).file;
        State before = step.at(i).before;
        int content = files.at(file).content;
        if (files.at(file).state != before) {
            if (before == Plus) {
                plusCopies[content]++;
            } else {
                plusCopies[content]--;
            }
            files[file].state = before;
        }
        touched.insert(content);
        changed << file;
    }
    updateColors(touched);
    return changed;
}

FileManager::Summary FileManager::summary() const
{
    Summary result;
    for (const File &file : files) {
        if (file.state == Plus) {
            result.plusFiles++;
            result.plusSize += file.size;
            if (file.color == Blue) {
                result.blueFiles++;
            }
        } else {
            result.minusFiles++;
            result.minusSize += file.size;
            if (file.color == Red) {
                result.redFiles++;
                result.redSize += file.size;
            }
        }
    }
    return result;
}

bool FileManager::save(QString plusName, QString minusName)
{
    problem.clear();
    Summary counts = summary();
    bool writePlus = (counts.plusFiles > 0);
    bool writeMinus = (counts.minusFiles > 0);

    CollectionWriter plusList;
    CollectionWriter minusList;
    if (writePlus == true) {
        plusList.open(plusName, first);
    }
    if (writeMinus == true) {
        minusList.open(minusName, first);
    }
    // The comments of both lists come first
    for (int i = 0; i < lines.size(); i++) {
        if (fileOfLine.at(i) >= 0) {
            continue;
        }
        if (writePlus == true) {
            plusList.writeLine(lines.at(i));
        }
        if (writeMinus == true) {
            minusList.writeLine(lines.at(i));
        }
    }
    // A file in both lists is written once, the same line twice tells nothing more
    QSet<QByteArray> written;
    for (int i = 0; i < lines.size(); i++) {
        int file = fileOfLine.at(i);
        if ((file < 0) or (written.contains(lines.at(i)) == true)) {
            continue;
        }
        written.insert(lines.at(i));
        if (files.at(file).state == Minus) {
            minusList.writeLine(lines.at(i));
        } else {
            plusList.writeLine(lines.at(i));
        }
    }

    if ((writePlus == true) and (plusList.flush() == false)) {
        problem = plusList.errorText();
        return false;
    }
    if ((writeMinus == true) and (minusList.flush() == false)) {
        problem = minusList.errorText();
        return false;
    }
    if ((writePlus == true) and (plusList.finish(first) == false)) {
        problem = plusList.errorText();
        return false;
    }
    if ((writeMinus == true) and (minusList.finish(first) == false)) {
        problem = minusList.errorText();
        return false;
    }
    return true;
}

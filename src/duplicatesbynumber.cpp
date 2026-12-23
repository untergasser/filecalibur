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

#include "duplicatesbynumber.h"
#include "pathorder.h"

#include <QSet>

#include <algorithm>

bool DuplicatesByNumber::open(QString fileName, QString hashType)
{
    hashToUse = hashType;
    if (input.open(fileName) == false) {
        problem = input.errorText();
        return false;
    }
    if (input.hasHash(hashType) == false) {
        problem = tr("The selected hash does not exist in the input file: ") + fileName;
        return false;
    }
    return true;
}

QString DuplicatesByNumber::errorText() const
{
    return problem;
}

QStringList DuplicatesByNumber::hashNames() const
{
    return input.hashNames();
}

bool DuplicatesByNumber::read(const PathConflicts &conflicts)
{
    QHash<QByteArray, int> contents;
    QHash<QByteArray, int> fileOfPath;
    while (input.readLine() == true) {
        if ((input.isComment() == false) and (conflicts.isOutdated(input) == true)) {
            continue;
        }
        if (isPurposeLine(input.line()) == true) {
            // The new lists get their own line
            continue;
        }
        lines << input.line();
        if (input.isComment() == true) {
            fileOfLine << -1;
            continue;
        }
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
            continue;
        }
        File file;
        file.line = lines.size() - 1;
        file.pathStart = input.beforePath().size();
        file.content = content;
        file.size = input.fileSize();
        files << file;
        fileOfPath.insert(pathKey, files.size() - 1);
        fileOfLine << files.size() - 1;
    }
    if (input.errorText().isEmpty() == false) {
        problem = input.errorText();
        return false;
    }
    buildGroups(contents.size());
    return true;
}

QByteArray DuplicatesByNumber::pathOf(int file) const
{
    return lines.at(files.at(file).line).mid(files.at(file).pathStart);
}

void DuplicatesByNumber::sortByPath(QList<int> &chosen) const
{
    QByteArrayList keys;
    keys.reserve(chosen.size());
    for (int file : chosen) {
        keys << sortKey(pathOf(file), FoldersFirst);
    }
    sortByKey(chosen, keys);
}

bool DuplicatesByNumber::isGroupBefore(const QList<int> &first, const QList<int> &second, const QHash<int, QByteArray> &firstKeys) const
{
    if (first.size() != second.size()) {
        return first.size() > second.size();
    }
    qint64 firstSize = files.at(first.first()).size;
    qint64 secondSize = files.at(second.first()).size;
    if (firstSize != secondSize) {
        return firstSize > secondSize;
    }
    return firstKeys.value(first.first()) < firstKeys.value(second.first());
}

void DuplicatesByNumber::buildGroups(int contentCount)
{
    QList<QList<int>> copies(contentCount);
    for (int i = 0; i < files.size(); i++) {
        // Empty files often have a task, for example as a mark for a program
        if ((files.at(i).size > 0) and (files.at(i).uncertain == false)) {
            copies[files.at(i).content] << i;
        }
    }
    QHash<int, QByteArray> firstKeys;
    for (QList<int> &group : copies) {
        if (group.size() < 2) {
            continue;
        }
        sortByPath(group);
        firstKeys.insert(group.first(), sortKey(pathOf(group.first()), FoldersFirst));
        groups << group;
    }
    std::sort(groups.begin(), groups.end(), [this, &firstKeys](const QList<int> &first, const QList<int> &second) {
        return isGroupBefore(first, second, firstKeys);
    });
    for (int group = 0; group < groups.size(); group++) {
        for (int file : groups.at(group)) {
            files[file].group = group;
        }
    }
}

int DuplicatesByNumber::groupCount() const
{
    return groups.size();
}

QList<int> DuplicatesByNumber::filesOf(int group) const
{
    return groups.at(group);
}

qint64 DuplicatesByNumber::groupSize(int group) const
{
    return files.at(groups.at(group).first()).size;
}

QByteArrayList DuplicatesByNumber::groupHashes(int group) const
{
    const File &file = files.at(groups.at(group).first());
    // The size comes first, and the field after the last comma is empty
    QByteArrayList fields = lines.at(file.line).left(file.pathStart).split(',');
    return fields.mid(1, hashNames().size());
}

bool DuplicatesByNumber::isDone(int group) const
{
    int open = 0;
    int staying = 0;
    for (int file : groups.at(group)) {
        if (files.at(file).state == Open) {
            open++;
        }
        if (files.at(file).state != Deleted) {
            staying++;
        }
    }
    return (open == 0) or (staying <= 1);
}

int DuplicatesByNumber::groupOf(int file) const
{
    return files.at(file).group;
}

DuplicatesByNumber::State DuplicatesByNumber::state(int file) const
{
    return files.at(file).state;
}

QString DuplicatesByNumber::fileText(int file) const
{
    return collectionText(pathOf(file));
}

bool DuplicatesByNumber::canDelete(int file) const
{
    if ((files.at(file).group < 0) or (files.at(file).state == Deleted)) {
        return false;
    }
    int staying = 0;
    for (int other : groups.at(files.at(file).group)) {
        if (files.at(other).state != Deleted) {
            staying++;
        }
    }
    return staying > 1;
}

void DuplicatesByNumber::setState(int file, State newState, Step &step)
{
    if (files.at(file).state == newState) {
        return;
    }
    Change change;
    change.file = file;
    change.before = files.at(file).state;
    step.changes << change;
    files[file].state = newState;
}

void DuplicatesByNumber::addStep(const Step &step)
{
    if (step.changes.isEmpty() == false) {
        steps << step;
    }
}

void DuplicatesByNumber::keepOnly(int file)
{
    if (files.at(file).group < 0) {
        return;
    }
    Step step;
    step.file = file;
    setState(file, Kept, step);
    for (int other : groups.at(files.at(file).group)) {
        if (files.at(other).state == Open) {
            setState(other, Deleted, step);
        }
    }
    addStep(step);
}

void DuplicatesByNumber::keep(int file)
{
    if (files.at(file).group < 0) {
        return;
    }
    Step step;
    step.file = file;
    setState(file, Kept, step);
    addStep(step);
}

bool DuplicatesByNumber::remove(int file)
{
    if (canDelete(file) == false) {
        return false;
    }
    Step step;
    step.file = file;
    setState(file, Deleted, step);
    addStep(step);
    return true;
}

bool DuplicatesByNumber::canUndo() const
{
    return steps.isEmpty() == false;
}

int DuplicatesByNumber::undo()
{
    if (steps.isEmpty() == true) {
        return -1;
    }
    Step step = steps.takeLast();
    for (int i = step.changes.size() - 1; i >= 0; i--) {
        files[step.changes.at(i).file].state = step.changes.at(i).before;
    }
    return step.file;
}

DuplicatesByNumber::Summary DuplicatesByNumber::summary() const
{
    Summary result;
    result.groups = groups.size();
    for (int group = 0; group < groups.size(); group++) {
        if (isDone(group) == false) {
            result.openGroups++;
        }
    }
    result.files = files.size();
    for (const File &file : files) {
        if (file.state == Deleted) {
            result.toDelete++;
            result.sizeToDelete += file.size;
        }
    }
    return result;
}

bool DuplicatesByNumber::save(QString keepName, QString deleteName)
{
    problem.clear();

    // To be safe checked once more: a copy of every deleted file has to stay
    QSet<int> staying;
    for (const File &file : files) {
        if ((file.state != Deleted) and (file.uncertain == false)) {
            staying.insert(file.content);
        }
    }
    for (int i = 0; i < files.size(); i++) {
        if ((files.at(i).state == Deleted) and (staying.contains(files.at(i).content) == false)) {
            problem = tr("Nothing was saved, no duplicate of this file would be left: ") + fileText(i);
            return false;
        }
    }

    CollectionWriter keepList;
    CollectionWriter deleteList;
    keepList.open(keepName, input);
    deleteList.open(deleteName, input);
    keepList.writeLine(keepListLine());
    deleteList.writeLine(deleteListLine());
    for (int i = 0; i < lines.size(); i++) {
        int file = fileOfLine.at(i);
        if (file < 0) {
            keepList.writeLine(lines.at(i));
            deleteList.writeLine(lines.at(i));
        } else if (files.at(file).state == Deleted) {
            deleteList.writeLine(lines.at(i));
        } else {
            keepList.writeLine(lines.at(i));
        }
    }
    if ((keepList.flush() == false) or (deleteList.flush() == false)) {
        problem = keepList.errorText();
        if (problem.isEmpty() == true) {
            problem = deleteList.errorText();
        }
        return false;
    }
    if (keepList.finish(input) == false) {
        problem = keepList.errorText();
        return false;
    }
    if (deleteList.finish(input) == false) {
        problem = deleteList.errorText();
        return false;
    }
    return true;
}

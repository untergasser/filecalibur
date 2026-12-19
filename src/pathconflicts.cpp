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

#include "pathconflicts.h"

static QByteArray contentOf(const CollectionReader &input)
{
    return input.beforePath().toLower();
}

void PathConflicts::note(const CollectionReader &input)
{
    QByteArray path = comparablePath(input.path());
    size_t content = qHash(contentOf(input));
    size_t known = contents.value(qHash(path), content);
    if (known != content) {
        paths.insert(path);
    }
    contents.insert(qHash(path), known);
}

bool PathConflicts::isFound() const
{
    return paths.isEmpty() == false;
}

void PathConflicts::collect(const CollectionReader &input, QString origin)
{
    QByteArray path = comparablePath(input.path());
    if (paths.contains(path) == false) {
        return;
    }
    if (numbers.contains(path) == false) {
        Conflict conflict;
        conflict.path = input.path();
        numbers.insert(path, conflicts.size());
        conflicts << conflict;
    }
    Conflict &conflict = conflicts[numbers.value(path)];
    QByteArray content = contentOf(input);
    for (const Entry &known : conflict.entries) {
        if (known.content == content) {
            return;
        }
    }
    Entry entry;
    entry.origin = origin;
    entry.size = input.fileSize();
    entry.content = content;
    conflict.entries << entry;
    // A single entry needs no decision, note() can be wrong if two short values are equal by chance
    conflict.chosen = 0;
    if (conflict.entries.size() > 1) {
        conflict.chosen = -1;
    }
}

void PathConflicts::takeDecisionsFrom(const PathConflicts &other)
{
    for (Conflict &conflict : conflicts) {
        int number = other.numbers.value(comparablePath(conflict.path), -1);
        if ((number < 0) or (other.conflicts.at(number).chosen < 0)) {
            continue;
        }
        const Conflict &decided = other.conflicts.at(number);
        // With other entries than before it has to be decided again
        bool isSame = (decided.entries.size() == conflict.entries.size());
        for (int i = 0; (i < conflict.entries.size()) and (isSame == true); i++) {
            isSame = (decided.entries.at(i).content == conflict.entries.at(i).content);
        }
        if (isSame == true) {
            conflict.chosen = decided.chosen;
        }
    }
}

int PathConflicts::openDecisions() const
{
    int open = 0;
    for (const Conflict &conflict : conflicts) {
        if (conflict.chosen < 0) {
            open++;
        }
    }
    return open;
}

bool PathConflicts::isOutdated(const CollectionReader &input) const
{
    if (conflicts.isEmpty() == true) {
        return false;
    }
    int number = numbers.value(comparablePath(input.path()), -1);
    if (number < 0) {
        return false;
    }
    const Conflict &conflict = conflicts.at(number);
    return conflict.entries.at(conflict.chosen).content != contentOf(input);
}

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

#ifndef PATHCONFLICTS_H
#define PATHCONFLICTS_H

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QSet>
#include <QString>

#include "collection.h"

// A file is in a list only once. If a path is there several times with different contents, only one
// of these entries can be right. The user chooses it in DialogPathConflicts, the others are left out.
class PathConflicts
{
public:
    struct Entry
    {
        // Where it comes from, for the screen
        QString origin;
        qint64 size = 0;
        // Size and all hashes
        QByteArray content;
    };

    struct Conflict
    {
        QByteArray path;
        QList<Entry> entries;
        // The number of the valid entry, -1 without a decision
        int chosen = -1;
    };

    // First all entries of all lists are noted, then those with a conflict are collected
    void note(const CollectionReader &input);
    bool isFound() const;
    void collect(const CollectionReader &input, QString origin);
    // The same decisions do not have to be made again for the same list
    void takeDecisionsFrom(const PathConflicts &other);
    int openDecisions() const;

    // Only for entries. True if the user has chosen another entry with this path.
    bool isOutdated(const CollectionReader &input) const;

    QList<Conflict> conflicts;

private:
    // For every path the content, only compared and therefore saved short
    QHash<size_t, size_t> contents;
    QSet<QByteArray> paths;
    QHash<QByteArray, int> numbers;
};

#endif // PATHCONFLICTS_H

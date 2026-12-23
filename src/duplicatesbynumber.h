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

#ifndef DUPLICATESBYNUMBER_H
#define DUPLICATESBYNUMBER_H

#include <QByteArrayList>
#include <QCoreApplication>
#include <QHash>
#include <QList>
#include <QStringList>

#include "collection.h"
#include "pathconflicts.h"

// Collects the files of a list with the same content in groups, the group with the most copies
// first. The user decides for each copy if it is deleted. The last copy of a group always stays.
// The same path twice is one file, and empty files are in no group.
class DuplicatesByNumber
{
    Q_DECLARE_TR_FUNCTIONS(DuplicatesByNumber)

public:
    // An open file is kept, but keepOnly() of another file deletes it. A kept file stays in any case.
    enum State { Open, Kept, Deleted };

    struct Summary
    {
        int groups = 0;
        int openGroups = 0;
        int files = 0;
        int toDelete = 0;
        qint64 sizeToDelete = 0;
    };

    bool open(QString fileName, QString hashType);
    // Entries that are outdated by a decision of the user are left out, also when saving
    bool read(const PathConflicts &conflicts);
    // First the list of the files to keep, so that there is never a list for deleting without it
    bool save(QString keepName, QString deleteName);
    QString errorText() const;

    QStringList hashNames() const;
    // With the same number of copies the larger files come first
    int groupCount() const;
    // Sorted by path
    QList<int> filesOf(int group) const;
    qint64 groupSize(int group) const;
    // In the order of hashNames()
    QByteArrayList groupHashes(int group) const;
    // Nothing is left to decide: every file has + or -, or only one file is not deleted
    bool isDone(int group) const;

    int groupOf(int file) const;
    State state(int file) const;
    QString fileText(int file) const;
    // False if it is deleted already or the last copy of its group that is not deleted
    bool canDelete(int file) const;

    // "+ (del rest)": the file stays, the open files of its group are deleted
    void keepOnly(int file);
    // "+"
    void keep(int file);
    // "-", refused for the last copy
    bool remove(int file);
    bool canUndo() const;
    // Takes back the last step and returns the file it was done for, -1 if there is none
    int undo();

    Summary summary() const;

private:
    struct File
    {
        int line = 0;
        int pathStart = 0;
        int content = 0;
        qint64 size = 0;
        int group = -1;
        State state = Open;
        // The list has this path twice with different contents, although this was decided before.
        // Such a file stays and does not count as a copy.
        bool uncertain = false;
    };

    struct Change
    {
        int file = 0;
        State before = Open;
    };

    struct Step
    {
        // The file the user chose
        int file = 0;
        QList<Change> changes;
    };

    QByteArray pathOf(int file) const;
    void sortByPath(QList<int> &chosen) const;
    // The keys belong to the first file of each group
    bool isGroupBefore(const QList<int> &first, const QList<int> &second, const QHash<int, QByteArray> &firstKeys) const;
    void buildGroups(int contentCount);
    void setState(int file, State newState, Step &step);
    void addStep(const Step &step);

    CollectionReader input;
    QString hashToUse;
    QString problem;

    QList<QByteArray> lines;
    // -1 for comments. If a path is listed twice, both lines belong to the same file.
    QList<int> fileOfLine;
    QList<File> files;
    QList<QList<int>> groups;
    QList<Step> steps;
};

#endif // DUPLICATESBYNUMBER_H

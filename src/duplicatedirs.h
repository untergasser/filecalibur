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

#ifndef DUPLICATEDIRS_H
#define DUPLICATEDIRS_H

#include <QCoreApplication>
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QSet>

#include "collection.h"
#include "pathconflicts.h"

// Finds directories with the same files in a list. They are shown in groups, and in each group
// one directory is kept. A file can only be deleted if the kept directory of its group has the
// same content. Every file is in one group at most, so no other group can delete this copy.
class DuplicateDirs
{
    Q_DECLARE_TR_FUNCTIONS(DuplicateDirs)

public:
    // The files of a directory compared with the kept directory
    struct Comparison
    {
        int files = 0;
        int duplicates = 0;
        int missing = 0;
        int added = 0;
        // The same path in both directories, but another content
        int changed = 0;
        int larger = 0;
        int smaller = 0;
        int newer = 0;
        int older = 0;
        int withoutDate = 0;
    };

    // A file that differs, -1 where it does not exist
    struct Difference
    {
        int file = -1;
        int keptFile = -1;
    };

    struct Summary
    {
        int files = 0;
        int toDelete = 0;
        qint64 sizeToDelete = 0;
        int otherDuplicates = 0;
    };

    DuplicateDirs();

    bool open(QString fileName, QString hashType);
    // Entries that are outdated by a decision of the user are left out, also when saving
    bool read(const PathConflicts &conflicts);
    // First the list of the files to keep, so that there is never a list for deleting without it
    bool save(QString keepName, QString deleteName);
    QString errorText() const;
    void takeChoicesFrom(const DuplicateDirs &other);
    // True if the user has decided anything
    bool hasChoices() const;

    // A directory belongs to a group if at least this percentage of its files is in another one.
    // With onlyTop copied directories with subdirectories are shown as one, also if single files
    // differ. Otherwise every directory is shown alone.
    void search(bool onlyTop, int percent);

    int groupCount() const;
    int keptDir(int group) const;
    QList<int> otherDirs(int group) const;
    // The comparison has to be repeated afterwards
    void keepDir(int group, int number);
    bool isBetterToKeep(int number, int other) const;
    void compareGroup(int group);
    void setReadDates(bool wanted);

    void setDeleteFrom(int number, bool wanted);
    bool isDeletedFrom(int number) const;

    const Comparison &comparison(int number) const;
    QList<Difference> differences(int group, int number);
    // The files that are also in the kept directory, these can be deleted
    QList<int> duplicateFiles(int group, int number);
    Summary summary() const;

    QString dirText(int number) const;
    // The path inside of the directory
    QString fileText(int number, int file) const;
    qint64 fileSize(int file) const;
    // The list has no dates, so this looks at the file itself. Invalid if it is not there any more
    QDateTime changeTime(int file);
    static bool isNewer(QDateTime time, QDateTime other);

    // The tree of the directories in the list, -1 is above the top
    int treeDir(int number) const;
    int parentDir(int dir) const;
    QString nameText(int dir) const;
    // In the order of the names
    bool isDirBefore(int dir, int other) const;
    bool isReference(int dir) const;
    void setReferences(QList<int> chosen);

private:
    struct File
    {
        int line = 0;
        int pathStart = 0;
        int dir = 0;
        int name = 0;
        int content = 0;
        qint64 size = 0;
        // The list has this path twice with different contents, although this was decided before.
        // Such a file stays and does not count as a copy.
        bool uncertain = false;
        bool duplicate = false;
    };

    struct Dir
    {
        int parent = -1;
        int name = 0;
        int depth = 0;
        QByteArray key;
        QByteArray shownPath;
        QList<int> children;
        // The place in dirOrder, all directories inside are neighbours
        int rank = 0;
        int lastRank = 0;
        // The files of the directory itself, followed by those of the directories inside
        int firstFile = 0;
        int directFiles = 0;
        int endFile = 0;
    };

    // Two directories with the same files in the same places
    struct Pair
    {
        int common = 0;
        int subdirs = 0;
        bool direct = false;
    };

    // Two subdirectories that count for the directories above them
    struct Step
    {
        quint64 parents = 0;
        int first = 0;
        int second = 0;
        int common = 0;
        bool sameName = false;
    };

    // How many copies of a content are in a directory
    struct Place
    {
        int number = 0;
        int count = 0;
    };

    // A directory as it is shown, alone or with everything inside
    struct ShownDir
    {
        int dir = 0;
        bool whole = false;
        int files = 0;
        int filledFiles = 0;
        // The directory that has the most files of this one
        int link = -1;
        int linkCount = 0;
        bool deleteFrom = true;
        Comparison comparison;
    };

    struct Group
    {
        int kept = 0;
        QList<int> members;
    };

    QByteArray pathOf(int file) const;
    QString pathText(int dir) const;
    int nameNumber(QByteArray name);
    int dirNumber(QByteArray key, QByteArray shownPath);
    void buildDirs();
    void orderFiles();
    void countContents();
    bool isComparedPair(int first, int second, int count) const;
    bool isInside(int dir, int outer) const;
    int filledFilesOf(int dir) const;
    QList<Place> placesOf(int content, const QList<int> &owners) const;

    void addToPair(int first, int second, int common, bool direct);
    void findPairs(int percent);
    void addSteps(QList<Step> steps);
    bool isSimilar(int first, int second, int common, int percent) const;
    int addShownDir(int dir, bool whole);
    void addTopDirs(int percent);
    void addSingleDirs();
    void countShownFiles();
    void linkShownDirs(int percent);
    int leaderOf(int number);
    bool isSplitCopy(int dir, const QList<int> &parts, const QList<int> &groupSizes, int percent);
    void mergeParts(int percent);
    void buildGroups();

    QList<int> filesOf(int number) const;
    void countKept(const QList<int> &keptFiles, int step);
    Comparison compareDir(int number, int kept, QList<Difference> *differences);
    int placeInKept(int number, int kept) const;
    int mappedDir(int dir, QHash<int, int> &mapped) const;
    int counterpartOf(int file, int kept, QHash<int, int> &mapped) const;
    bool isToDelete(int file) const;

    CollectionReader input;
    QString hashToUse;
    QString problem;
    bool onlyTopDirs;
    bool readDates;

    QList<QByteArray> lines;
    QList<int> fileOfLine;
    QList<File> files;
    QList<int> dirOfFile;
    QList<int> filledBefore;
    QHash<QByteArray, int> nameNumbers;

    QList<Dir> dirs;
    QList<int> dirOrder;
    QHash<QByteArray, int> dirNumbers;
    QHash<quint64, int> childNumbers;

    // The files with the same content are neighbours in copies
    int contentCount;
    QList<int> copiesStart;
    QList<int> copies;
    QList<int> inKept;
    int manyCopies;

    QHash<quint64, Pair> pairs;
    QList<QList<quint64>> pairLevels;
    QHash<int, QList<Place>> similarDirs;

    QList<ShownDir> shown;
    QList<int> shownOfFile;
    QList<int> leaders;
    QList<Group> groups;
    QHash<int, QDateTime> changeTimes;

    // The choices of the user for the next search. They are valid for everything inside of the
    // directory, the latest one wins.
    struct Choice
    {
        int time = 0;
        bool wanted = true;
    };
    Choice choiceFor(int dir, const QHash<QByteArray, Choice> &choices) const;
    int lastChoice;
    QHash<QByteArray, Choice> keepChoices;
    QHash<QByteArray, Choice> deleteChoices;
    QSet<QByteArray> referenceKeys;
};

#endif // DUPLICATEDIRS_H

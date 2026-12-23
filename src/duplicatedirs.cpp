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

#include "duplicatedirs.h"
#include "pathorder.h"

#include <QFileInfo>
#include <algorithm>

// If all pairs of copies are more than this, the search takes too long. Then of the files with
// the most copies only the first ones and the neighbours are compared. This is enough to find
// the directories in nearly all cases, and what is not found stays.
static const qint64 maxPairs = 5000000;
static const int fewCopies = 10;

static quint64 pairKey(int first, int second)
{
    return (quint64(first) << 32) | quint64(second);
}

static int firstOf(quint64 key)
{
    return int(key >> 32);
}

static int secondOf(quint64 key)
{
    return int(key & 0xffffffff);
}

// The rest of a path inside of a directory
static QByteArray pathInside(QByteArray path, QByteArray dirPath)
{
    QByteArray rest = path.mid(dirPath.size());
    if ((dirPath.isEmpty() == true) or (dirPath == "/") or (dirPath == "\\")) {
        return rest;
    }
    return rest.mid(1);
}

bool DuplicateDirs::isNewer(QDateTime time, QDateTime other)
{
    // Some file systems store the time only in steps of two seconds
    return other.secsTo(time) > 2;
}

DuplicateDirs::DuplicateDirs()
{
    onlyTopDirs = true;
    readDates = true;
    contentCount = 0;
    manyCopies = 0;
    lastChoice = 0;
}

QString DuplicateDirs::errorText() const
{
    return problem;
}

void DuplicateDirs::takeChoicesFrom(const DuplicateDirs &other)
{
    lastChoice = other.lastChoice;
    keepChoices = other.keepChoices;
    deleteChoices = other.deleteChoices;
    referenceKeys = other.referenceKeys;
}

bool DuplicateDirs::hasChoices() const
{
    return (lastChoice > 0) or (referenceKeys.isEmpty() == false);
}

bool DuplicateDirs::open(QString fileName, QString hashType)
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

bool DuplicateDirs::read(const PathConflicts &conflicts)
{
    QHash<QByteArray, int> contents;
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
            continue;
        }
        File file;
        file.line = lines.size() - 1;
        file.pathStart = input.beforePath().size();
        file.size = input.fileSize();
        QByteArray content = QByteArray::number(file.size) + "," + input.hash(hashToUse);
        file.content = contents.value(content, contents.size());
        contents.insert(content, file.content);
        files << file;
    }
    if (input.errorText().isEmpty() == false) {
        problem = input.errorText();
        return false;
    }
    contentCount = contents.size();

    buildDirs();
    orderFiles();
    countContents();
    return true;
}

QByteArray DuplicateDirs::pathOf(int file) const
{
    return lines.at(files.at(file).line).mid(files.at(file).pathStart);
}

int DuplicateDirs::nameNumber(QByteArray name)
{
    int number = nameNumbers.value(name, nameNumbers.size());
    nameNumbers.insert(name, number);
    return number;
}

// A new directory is added with all directories above it
int DuplicateDirs::dirNumber(QByteArray key, QByteArray shownPath)
{
    if (dirNumbers.contains(key) == true) {
        return dirNumbers.value(key);
    }
    Dir dir;
    dir.key = key;
    dir.shownPath = shownPath;
    int cut = key.lastIndexOf('/');
    bool isDrive = (key.size() == 2) and (key.at(1) == ':');
    bool isServer = (key.startsWith("//") == true) and (cut < 2);
    if ((key.isEmpty() == true) or (key == "/") or (isDrive == true) or (isServer == true)) {
        dir.name = nameNumber(key);
    } else {
        if (cut < 0) {
            dir.parent = dirNumber("", "");
        } else if (cut == 0) {
            dir.parent = dirNumber("/", shownPath.left(1));
        } else {
            dir.parent = dirNumber(key.left(cut), shownPath.left(cut));
        }
        dir.name = nameNumber(key.mid(cut + 1));
        dir.depth = dirs.at(dir.parent).depth + 1;
    }

    int number = dirs.size();
    dirs << dir;
    dirNumbers.insert(key, number);
    if (dir.parent >= 0) {
        dirs[dir.parent].children << number;
        childNumbers.insert(pairKey(dir.parent, dir.name), number);
    }
    return number;
}

void DuplicateDirs::buildDirs()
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

    for (int i = 0; i < files.size(); i++) {
        QByteArray path = pathOf(i);
        QByteArray key = comparablePath(path);
        if ((isWindowsPath(path) == false) and (hasSlash == false)) {
            key.replace('\\', '/');
        }
        int cut = key.lastIndexOf('/');
        int dir = 0;
        if (cut < 0) {
            dir = dirNumber("", "");
        } else if (cut == 0) {
            dir = dirNumber("/", path.left(1));
        } else {
            dir = dirNumber(key.left(cut), path.left(cut));
        }
        files[i].dir = dir;
        files[i].name = nameNumber(key.mid(cut + 1));
    }
}

// Afterwards all files of a directory and of everything inside are neighbours
void DuplicateDirs::orderFiles()
{
    QList<int> waiting;
    for (int i = dirs.size() - 1; i >= 0; i--) {
        if (dirs.at(i).parent < 0) {
            waiting << i;
        }
    }
    while (waiting.isEmpty() == false) {
        int number = waiting.takeLast();
        dirs[number].rank = dirOrder.size();
        dirs[number].lastRank = dirOrder.size();
        dirOrder << number;
        waiting << dirs.at(number).children;
    }
    for (int i = dirOrder.size() - 1; i >= 0; i--) {
        int number = dirOrder.at(i);
        int parent = dirs.at(number).parent;
        if (parent >= 0) {
            dirs[parent].lastRank = qMax(dirs.at(parent).lastRank, dirs.at(number).lastRank);
        }
    }

    std::sort(files.begin(), files.end(), [this](const File &first, const File &second) {
        int firstRank = dirs.at(first.dir).rank;
        int secondRank = dirs.at(second.dir).rank;
        if (firstRank != secondRank) {
            return firstRank < secondRank;
        }
        if (first.name != second.name) {
            return first.name < second.name;
        }
        return first.line < second.line;
    });

    // The same path twice is the same file and no duplicate
    fileOfLine.fill(-1, lines.size());
    QList<File> singleFiles;
    for (const File &file : files) {
        bool isSame = (singleFiles.isEmpty() == false) and (singleFiles.last().dir == file.dir) and (singleFiles.last().name == file.name);
        if (isSame == false) {
            singleFiles << file;
        } else if (singleFiles.last().content != file.content) {
            singleFiles.last().uncertain = true;
        }
        fileOfLine[file.line] = singleFiles.size() - 1;
    }
    files = singleFiles;

    filledBefore.fill(0, files.size() + 1);
    for (int i = 0; i < files.size(); i++) {
        dirs[files.at(i).dir].directFiles++;
        dirOfFile << files.at(i).dir;
        filledBefore[i + 1] = filledBefore.at(i);
        if (files.at(i).size > 0) {
            filledBefore[i + 1]++;
        }
    }
    int position = 0;
    for (int number : dirOrder) {
        dirs[number].firstFile = position;
        position += dirs.at(number).directFiles;
    }
    for (int number : dirOrder) {
        int next = dirs.at(number).lastRank + 1;
        dirs[number].endFile = files.size();
        if (next < dirOrder.size()) {
            dirs[number].endFile = dirs.at(dirOrder.at(next)).firstFile;
        }
    }
}

void DuplicateDirs::countContents()
{
    copiesStart.fill(0, contentCount + 1);
    for (const File &file : files) {
        copiesStart[file.content + 1]++;
    }
    for (int i = 0; i < contentCount; i++) {
        copiesStart[i + 1] += copiesStart.at(i);
    }
    copies.fill(0, files.size());
    QList<int> next = copiesStart;
    for (int i = 0; i < files.size(); i++) {
        int content = files.at(i).content;
        copies[next.at(content)] = i;
        next[content]++;
    }
    inKept.fill(0, contentCount);

    manyCopies = files.size();
    qint64 pairCount = maxPairs + 1;
    while ((pairCount > maxPairs) and (manyCopies > 2 * fewCopies)) {
        pairCount = 0;
        for (int i = 0; i < contentCount; i++) {
            qint64 count = copiesStart.at(i + 1) - copiesStart.at(i);
            if (count <= manyCopies) {
                pairCount += count * (count - 1) / 2;
            } else {
                pairCount += count * 2 * fewCopies;
            }
        }
        if (pairCount > maxPairs) {
            manyCopies = manyCopies / 2;
        }
    }
}

bool DuplicateDirs::isComparedPair(int first, int second, int count) const
{
    return (count <= manyCopies) or (first < fewCopies) or (second <= first + fewCopies);
}

bool DuplicateDirs::isInside(int dir, int outer) const
{
    return (dirs.at(dir).rank > dirs.at(outer).rank) and (dirs.at(dir).rank <= dirs.at(outer).lastRank);
}

// Empty files are all equal and say nothing about their directory
int DuplicateDirs::filledFilesOf(int dir) const
{
    return filledBefore.at(dirs.at(dir).endFile) - filledBefore.at(dirs.at(dir).firstFile);
}

// The directories with this content, the owners are the numbers of the directories for all files
QList<DuplicateDirs::Place> DuplicateDirs::placesOf(int content, const QList<int> &owners) const
{
    QList<Place> places;
    int start = copiesStart.at(content);
    int end = copiesStart.at(content + 1);
    if ((end - start < 2) or (files.at(copies.at(start)).size == 0)) {
        return places;
    }
    QList<int> numbers;
    for (int i = start; i < end; i++) {
        int file = copies.at(i);
        if (files.at(file).uncertain == false) {
            numbers << owners.at(file);
        }
    }
    std::sort(numbers.begin(), numbers.end());
    for (int number : numbers) {
        if ((places.isEmpty() == true) or (places.last().number != number)) {
            Place place;
            place.number = number;
            places << place;
        }
        places.last().count++;
    }
    return places;
}

void DuplicateDirs::addToPair(int first, int second, int common, bool direct)
{
    quint64 key = pairKey(qMin(first, second), qMax(first, second));
    if (pairs.contains(key) == false) {
        pairLevels[dirs.at(first).depth + dirs.at(second).depth] << key;
    }
    Pair &pair = pairs[key];
    pair.common += common;
    if (direct == true) {
        pair.direct = true;
    } else {
        pair.subdirs++;
    }
}

// True if at least this percentage of the larger directory is also in the other one
bool DuplicateDirs::isSimilar(int first, int second, int common, int percent) const
{
    int firstFiles = filledFilesOf(first);
    int secondFiles = filledFilesOf(second);
    // A copy can be inside of the original
    if (isInside(second, first) == true) {
        firstFiles -= secondFiles;
    } else if (isInside(first, second) == true) {
        secondFiles -= firstFiles;
    }
    qint64 most = qMax(firstFiles, secondFiles);
    return (most > 0) and (qint64(common) * 100 >= most * percent);
}

// Counts the files that two directories have in common. They also count for the directories
// above, if the subdirectories have the same name or are similar.
void DuplicateDirs::findPairs(int percent)
{
    int deepest = 0;
    for (const Dir &dir : dirs) {
        deepest = qMax(deepest, dir.depth);
    }
    pairs.clear();
    pairLevels.clear();
    pairLevels.resize(2 * deepest + 1);

    for (int content = 0; content < contentCount; content++) {
        QList<Place> places = placesOf(content, dirOfFile);
        for (int i = 0; i < places.size(); i++) {
            for (int j = i + 1; j < places.size(); j++) {
                if (isComparedPair(i, j, places.size()) == false) {
                    break;
                }
                addToPair(places.at(i).number, places.at(j).number, qMin(places.at(i).count, places.at(j).count), true);
            }
        }
    }

    for (int level = pairLevels.size() - 1; level > 0; level--) {
        QList<Step> steps;
        for (quint64 key : pairLevels.at(level)) {
            Step step;
            step.first = firstOf(key);
            step.second = secondOf(key);
            step.common = pairs.value(key).common;
            step.sameName = (dirs.at(step.first).name == dirs.at(step.second).name);
            bool isNested = (isInside(step.first, step.second) == true) or (isInside(step.second, step.first) == true);
            if ((isNested == true) or ((step.sameName == false) and (isSimilar(step.first, step.second, step.common, percent) == false))) {
                continue;
            }
            int firstParent = dirs.at(step.first).parent;
            int secondParent = dirs.at(step.second).parent;
            if ((firstParent >= 0) and (secondParent >= 0) and (firstParent != secondParent)) {
                step.parents = pairKey(qMin(firstParent, secondParent), qMax(firstParent, secondParent));
                steps << step;
            }
        }
        addSteps(steps);
    }
}

// Each subdirectory counts only once for the same two directories above, the best match first.
// Otherwise two copies side by side would make the directory above them similar as well.
void DuplicateDirs::addSteps(QList<Step> steps)
{
    std::sort(steps.begin(), steps.end(), [](const Step &first, const Step &second) {
        if (first.parents != second.parents) {
            return first.parents < second.parents;
        }
        if (first.sameName != second.sameName) {
            return first.sameName;
        }
        if (first.common != second.common) {
            return first.common > second.common;
        }
        return pairKey(first.first, first.second) < pairKey(second.first, second.second);
    });
    QSet<int> used;
    quint64 parents = 0;
    for (const Step &step : steps) {
        if (step.parents != parents) {
            parents = step.parents;
            used.clear();
        }
        if ((used.contains(step.first) == false) and (used.contains(step.second) == false)) {
            used.insert(step.first);
            used.insert(step.second);
            addToPair(firstOf(parents), secondOf(parents), step.common, false);
        }
    }
}

void DuplicateDirs::search(bool onlyTop, int percent)
{
    onlyTopDirs = onlyTop;
    shown.clear();
    groups.clear();
    similarDirs.clear();
    shownOfFile.fill(-1, files.size());
    for (File &file : files) {
        file.duplicate = false;
    }

    findPairs(percent);
    if (onlyTop == true) {
        addTopDirs(percent);
    }
    addSingleDirs();
    countShownFiles();
    linkShownDirs(percent);
    if (onlyTop == true) {
        mergeParts(percent);
        countShownFiles();
    }
    buildGroups();
}

int DuplicateDirs::addShownDir(int dir, bool whole)
{
    ShownDir shownDir;
    shownDir.dir = dir;
    shownDir.whole = whole;
    int number = shown.size();
    shown << shownDir;

    int end = dirs.at(dir).firstFile + dirs.at(dir).directFiles;
    if (whole == true) {
        end = dirs.at(dir).endFile;
    }
    for (int i = dirs.at(dir).firstFile; i < end; i++) {
        shownOfFile[i] = number;
    }
    return number;
}

// The top directories that have a similar one somewhere else
void DuplicateDirs::addTopDirs(int percent)
{
    QList<bool> hasSimilar;
    hasSimilar.fill(false, dirs.size());
    QHash<int, QList<int>> similarInside;
    for (auto entry = pairs.constBegin(); entry != pairs.constEnd(); ++entry) {
        // If only one subdirectory is equal, this one is shown and not the directory above
        if ((entry.value().direct == false) and (entry.value().subdirs < 2)) {
            continue;
        }
        int first = firstOf(entry.key());
        int second = secondOf(entry.key());
        if (isSimilar(first, second, entry.value().common, percent) == false) {
            continue;
        }
        hasSimilar[first] = true;
        hasSimilar[second] = true;
        if (isInside(second, first) == true) {
            similarInside[first] << dirs.at(second).rank;
        } else if (isInside(first, second) == true) {
            similarInside[second] << dirs.at(first).rank;
        }
    }

    int rank = 0;
    while (rank < dirOrder.size()) {
        int dir = dirOrder.at(rank);
        if (hasSimilar.at(dir) == false) {
            rank++;
            continue;
        }
        addShownDir(dir, true);
        // A copy inside of its original is shown as well
        QList<int> ranksInside = similarInside.value(dir);
        std::sort(ranksInside.begin(), ranksInside.end());
        int next = 0;
        for (int rankInside : ranksInside) {
            if (rankInside >= next) {
                addShownDir(dirOrder.at(rankInside), true);
                next = dirs.at(dirOrder.at(rankInside)).lastRank + 1;
            }
        }
        rank = dirs.at(dir).lastRank + 1;
    }
}

// All other directories, only with their own files
void DuplicateDirs::addSingleDirs()
{
    for (int dir : dirOrder) {
        if ((dirs.at(dir).directFiles > 0) and (shownOfFile.at(dirs.at(dir).firstFile) < 0)) {
            addShownDir(dir, false);
        }
    }
}

void DuplicateDirs::countShownFiles()
{
    for (ShownDir &shownDir : shown) {
        shownDir.files = 0;
        shownDir.filledFiles = 0;
    }
    for (int i = 0; i < files.size(); i++) {
        ShownDir &shownDir = shown[shownOfFile.at(i)];
        shownDir.files++;
        if (files.at(i).size > 0) {
            shownDir.filledFiles++;
        }
    }
}

// More files are better, then the shorter path, it is more likely the original
bool DuplicateDirs::isBetterToKeep(int number, int other) const
{
    const ShownDir &first = shown.at(number);
    const ShownDir &second = shown.at(other);
    if (first.files != second.files) {
        return first.files > second.files;
    }
    const Dir &firstDir = dirs.at(first.dir);
    const Dir &secondDir = dirs.at(second.dir);
    if (firstDir.depth != secondDir.depth) {
        return firstDir.depth < secondDir.depth;
    }
    if (firstDir.key.size() != secondDir.key.size()) {
        return firstDir.key.size() < secondDir.key.size();
    }
    return isDirBefore(first.dir, second.dir);
}

int DuplicateDirs::leaderOf(int number)
{
    while (leaders.at(number) != number) {
        leaders[number] = leaders.at(leaders.at(number));
        number = leaders.at(number);
    }
    return number;
}

// Links every directory to the one that has the most of its files
void DuplicateDirs::linkShownDirs(int percent)
{
    QHash<quint64, int> counts;
    for (int content = 0; content < contentCount; content++) {
        QList<Place> places = placesOf(content, shownOfFile);
        for (int i = 0; i < places.size(); i++) {
            for (int j = i + 1; j < places.size(); j++) {
                if (isComparedPair(i, j, places.size()) == false) {
                    break;
                }
                counts[pairKey(places.at(i).number, places.at(j).number)] += places.at(i).count;
                counts[pairKey(places.at(j).number, places.at(i).number)] += places.at(j).count;
            }
        }
    }
    for (auto entry = counts.constBegin(); entry != counts.constEnd(); ++entry) {
        ShownDir &from = shown[firstOf(entry.key())];
        int to = secondOf(entry.key());
        int count = entry.value();
        if (qint64(count) * 100 < qint64(from.filledFiles) * percent) {
            continue;
        }
        bool isBetter = (from.link < 0) or (count > from.linkCount);
        if ((isBetter == false) and (count == from.linkCount)) {
            isBetter = isBetterToKeep(to, from.link);
        }
        if (isBetter == true) {
            from.link = to;
            from.linkCount = count;
        }
    }

    leaders.clear();
    for (int i = 0; i < shown.size(); i++) {
        leaders << i;
    }
    for (int i = 0; i < shown.size(); i++) {
        if (shown.at(i).link >= 0) {
            leaders[leaderOf(i)] = leaderOf(shown.at(i).link);
        }
    }
}

// True if the files of the directory are spread over several parts here and are all in
// other directories of one group, like the photos of a year in twelve directories
bool DuplicateDirs::isSplitCopy(int dir, const QList<int> &parts, const QList<int> &groupSizes, int percent)
{
    int leader = -1;
    int linkedParts = 0;
    int linkedFiles = 0;
    for (int part : parts) {
        const ShownDir &shownDir = shown.at(part);
        if (shownDir.filledFiles == 0) {
            continue;
        }
        if (shownDir.link < 0) {
            // If it has the files of others, it has to be shown itself
            if (groupSizes.at(leaderOf(part)) > 1) {
                return false;
            }
            continue;
        }
        int target = shown.at(shownDir.link).dir;
        if ((target == dir) or (isInside(target, dir) == true)) {
            return false;
        }
        if (leader < 0) {
            leader = leaderOf(part);
        }
        if (leaderOf(part) != leader) {
            return false;
        }
        linkedParts++;
        linkedFiles += shownDir.filledFiles;
    }
    if ((linkedParts < 2) or (qint64(linkedFiles) * 100 < qint64(filledFilesOf(dir)) * percent)) {
        return false;
    }

    // Several copies of the same files are no parts and have to be shown one by one
    QHash<int, int> partOfContent;
    int repeated = 0;
    for (int i = dirs.at(dir).firstFile; i < dirs.at(dir).endFile; i++) {
        if (files.at(i).size == 0) {
            continue;
        }
        int known = partOfContent.value(files.at(i).content, shownOfFile.at(i));
        partOfContent.insert(files.at(i).content, known);
        if (known != shownOfFile.at(i)) {
            repeated++;
        }
    }
    return repeated * 10 <= filledFilesOf(dir);
}

void DuplicateDirs::mergeParts(int percent)
{
    QList<int> byRank;
    for (int i = 0; i < shown.size(); i++) {
        byRank << i;
    }
    std::sort(byRank.begin(), byRank.end(), [this](int first, int second) {
        return dirs.at(shown.at(first).dir).rank < dirs.at(shown.at(second).dir).rank;
    });

    QList<int> groupSizes;
    groupSizes.fill(0, shown.size());
    for (int i = 0; i < shown.size(); i++) {
        groupSizes[leaderOf(i)]++;
    }

    int rank = 0;
    int start = 0;
    while (rank < dirOrder.size()) {
        int dir = dirOrder.at(rank);
        while ((start < byRank.size()) and (dirs.at(shown.at(byRank.at(start)).dir).rank < rank)) {
            start++;
        }
        QList<int> parts;
        bool isWhole = false;
        for (int i = start; i < byRank.size(); i++) {
            const ShownDir &shownDir = shown.at(byRank.at(i));
            if (dirs.at(shownDir.dir).rank > dirs.at(dir).lastRank) {
                break;
            }
            if ((shownDir.dir == dir) and (shownDir.whole == true)) {
                isWhole = true;
                break;
            }
            parts << byRank.at(i);
        }
        if (isWhole == true) {
            rank = dirs.at(dir).lastRank + 1;
            continue;
        }
        if ((parts.size() < 2) or (isSplitCopy(dir, parts, groupSizes, percent) == false)) {
            rank++;
            continue;
        }
        int linkedPart = parts.first();
        for (int part : parts) {
            if (shown.at(part).link >= 0) {
                linkedPart = part;
            }
        }
        int number = addShownDir(dir, true);
        shown[number].link = shown.at(linkedPart).link;
        leaders << number;
        leaders[number] = leaderOf(linkedPart);
        rank = dirs.at(dir).lastRank + 1;
    }
}

// The latest choice for this directory or one above it, without any choice the time is 0
DuplicateDirs::Choice DuplicateDirs::choiceFor(int dir, const QHash<QByteArray, Choice> &choices) const
{
    Choice latest;
    while (dir >= 0) {
        Choice choice = choices.value(dirs.at(dir).key);
        if (choice.time > latest.time) {
            latest = choice;
        }
        dir = dirs.at(dir).parent;
    }
    return latest;
}

void DuplicateDirs::buildGroups()
{
    QHash<int, QList<int>> members;
    for (int i = 0; i < shown.size(); i++) {
        // Parts without files were merged
        if (shown.at(i).files > 0) {
            members[leaderOf(i)] << i;
        }
    }

    for (int leader = 0; leader < shown.size(); leader++) {
        Group group;
        group.members = members.value(leader);
        if (group.members.size() < 2) {
            continue;
        }
        std::sort(group.members.begin(), group.members.end(), [this](int first, int second) {
            return isDirBefore(shown.at(first).dir, shown.at(second).dir);
        });
        group.kept = group.members.first();
        for (int number : group.members) {
            int time = choiceFor(shown.at(number).dir, keepChoices).time;
            int keptTime = choiceFor(shown.at(group.kept).dir, keepChoices).time;
            if ((time > keptTime) or ((time == keptTime) and (isBetterToKeep(number, group.kept) == true))) {
                group.kept = number;
            }
            shown[number].deleteFrom = choiceFor(shown.at(number).dir, deleteChoices).wanted;
        }
        groups << group;
    }

    // The largest groups first
    QHash<int, int> sizes;
    for (const Group &group : groups) {
        int size = 0;
        for (int number : group.members) {
            size += shown.at(number).files;
        }
        sizes.insert(group.members.first(), size - shown.at(group.kept).files);
    }
    std::sort(groups.begin(), groups.end(), [this, &sizes](const Group &first, const Group &second) {
        int firstSize = sizes.value(first.members.first());
        int secondSize = sizes.value(second.members.first());
        if (firstSize != secondSize) {
            return firstSize > secondSize;
        }
        return isDirBefore(shown.at(first.members.first()).dir, shown.at(second.members.first()).dir);
    });

    QSet<int> shownDirs;
    for (const Group &group : groups) {
        for (int number : group.members) {
            shownDirs.insert(shown.at(number).dir);
        }
    }
    for (auto entry = pairs.constBegin(); entry != pairs.constEnd(); ++entry) {
        int first = firstOf(entry.key());
        int second = secondOf(entry.key());
        Place place;
        place.count = entry.value().common;
        if (shownDirs.contains(first) == true) {
            place.number = second;
            similarDirs[first] << place;
        }
        if (shownDirs.contains(second) == true) {
            place.number = first;
            similarDirs[second] << place;
        }
    }
}

int DuplicateDirs::groupCount() const
{
    return groups.size();
}

int DuplicateDirs::keptDir(int group) const
{
    return groups.at(group).kept;
}

QList<int> DuplicateDirs::otherDirs(int group) const
{
    QList<int> others = groups.at(group).members;
    others.removeOne(groups.at(group).kept);
    return others;
}

void DuplicateDirs::keepDir(int group, int number)
{
    lastChoice++;
    Choice choice;
    choice.time = lastChoice;
    keepChoices.insert(dirs.at(shown.at(number).dir).key, choice);
    groups[group].kept = number;
}

void DuplicateDirs::setReadDates(bool wanted)
{
    readDates = wanted;
}

void DuplicateDirs::setDeleteFrom(int number, bool wanted)
{
    lastChoice++;
    Choice choice;
    choice.time = lastChoice;
    choice.wanted = wanted;
    deleteChoices.insert(dirs.at(shown.at(number).dir).key, choice);
    shown[number].deleteFrom = wanted;
}

bool DuplicateDirs::isDeletedFrom(int number) const
{
    return shown.at(number).deleteFrom;
}

const DuplicateDirs::Comparison &DuplicateDirs::comparison(int number) const
{
    return shown.at(number).comparison;
}

QList<int> DuplicateDirs::filesOf(int number) const
{
    const Dir &dir = dirs.at(shown.at(number).dir);
    int end = dir.firstFile + dir.directFiles;
    if (shown.at(number).whole == true) {
        end = dir.endFile;
    }
    QList<int> found;
    for (int i = dir.firstFile; i < end; i++) {
        // Another directory of the group can be inside
        if (shownOfFile.at(i) == number) {
            found << i;
        }
    }
    return found;
}

void DuplicateDirs::countKept(const QList<int> &keptFiles, int step)
{
    for (int file : keptFiles) {
        if (files.at(file).uncertain == false) {
            inKept[files.at(file).content] += step;
        }
    }
}

void DuplicateDirs::compareGroup(int group)
{
    int kept = groups.at(group).kept;
    QList<int> keptFiles = filesOf(kept);
    for (int file : keptFiles) {
        files[file].duplicate = false;
    }
    shown[kept].comparison = Comparison();
    shown[kept].comparison.files = keptFiles.size();

    countKept(keptFiles, 1);
    for (int number : otherDirs(group)) {
        shown[number].comparison = compareDir(number, kept, nullptr);
    }
    countKept(keptFiles, -1);
}

QList<DuplicateDirs::Difference> DuplicateDirs::differences(int group, int number)
{
    QList<Difference> found;
    int kept = groups.at(group).kept;
    if (number != kept) {
        QList<int> keptFiles = filesOf(kept);
        countKept(keptFiles, 1);
        compareDir(number, kept, &found);
        countKept(keptFiles, -1);
    }
    return found;
}

QList<int> DuplicateDirs::duplicateFiles(int group, int number)
{
    QList<int> found;
    int kept = groups.at(group).kept;
    if (number == kept) {
        return found;
    }
    QList<int> keptFiles = filesOf(kept);
    countKept(keptFiles, 1);
    compareDir(number, kept, nullptr);
    countKept(keptFiles, -1);
    for (int file : filesOf(number)) {
        if (files.at(file).duplicate == true) {
            found << file;
        }
    }
    return found;
}

// Needs countKept() before. Marks the files that can be deleted.
DuplicateDirs::Comparison DuplicateDirs::compareDir(int number, int kept, QList<Difference> *differences)
{
    Comparison result;
    QSet<int> contents;
    // Files of the kept directory with the same path inside, but another content, and empty files
    QSet<int> counterparts;
    int keptCount = shown.at(kept).files;
    int foundInKept = 0;
    QHash<int, int> mapped;
    mapped.insert(shown.at(number).dir, placeInKept(number, kept));

    for (int file : filesOf(number)) {
        File &current = files[file];
        current.duplicate = false;
        result.files++;
        if ((current.size > 0) and (contents.contains(current.content) == false)) {
            contents.insert(current.content);
            foundInKept += inKept.at(current.content);
        }
        if ((current.size > 0) and (current.uncertain == false) and (inKept.at(current.content) > 0)) {
            current.duplicate = true;
            result.duplicates++;
            continue;
        }

        int counterpart = counterpartOf(file, kept, mapped);
        Difference difference;
        difference.file = file;
        difference.keptFile = counterpart;
        if (counterpart < 0) {
            result.added++;
            if (differences != nullptr) {
                differences->append(difference);
            }
            continue;
        }
        counterparts.insert(counterpart);
        const File &keptFile = files.at(counterpart);
        bool isCertain = (current.uncertain == false) and (keptFile.uncertain == false);
        if ((current.size == 0) and (keptFile.size == 0) and (isCertain == true)) {
            // An empty file in the same place is no difference, but it is never deleted
            continue;
        }
        result.changed++;
        if (current.size > keptFile.size) {
            result.larger++;
        } else if (current.size < keptFile.size) {
            result.smaller++;
        }
        QDateTime time = changeTime(file);
        QDateTime keptTime = changeTime(counterpart);
        if ((time.isValid() == false) or (keptTime.isValid() == false)) {
            result.withoutDate++;
        } else if (isNewer(time, keptTime) == true) {
            result.newer++;
        } else if (isNewer(keptTime, time) == true) {
            result.older++;
        }
        if (differences != nullptr) {
            differences->append(difference);
        }
    }

    for (int counterpart : counterparts) {
        const File &keptFile = files.at(counterpart);
        bool isCounted = (keptFile.size > 0) and (keptFile.uncertain == false) and (contents.contains(keptFile.content) == true);
        if (isCounted == false) {
            foundInKept++;
        }
    }
    result.missing = keptCount - foundInKept;

    if (differences != nullptr) {
        for (int file : filesOf(kept)) {
            const File &keptFile = files.at(file);
            bool isFound = (keptFile.size > 0) and (keptFile.uncertain == false) and (contents.contains(keptFile.content) == true);
            if ((isFound == false) and (counterparts.contains(file) == false)) {
                Difference difference;
                difference.keptFile = file;
                differences->append(difference);
            }
        }
    }
    return result;
}

// A small directory can be the copy of a part of the kept one. This is the place in the
// kept directory with the most common files.
int DuplicateDirs::placeInKept(int number, int kept) const
{
    int keptTop = shown.at(kept).dir;
    int best = keptTop;
    int bestCount = 0;
    const QList<Place> places = similarDirs.value(shown.at(number).dir);
    for (const Place &place : places) {
        bool isPart = (place.number == keptTop);
        if ((shown.at(kept).whole == true) and (isInside(place.number, keptTop) == true)) {
            // Another directory of the group can be inside
            isPart = (shownOfFile.at(dirs.at(place.number).firstFile) == kept);
        }
        if (isPart == false) {
            continue;
        }
        if ((place.count > bestCount) or ((place.count == bestCount) and (dirs.at(place.number).rank < dirs.at(best).rank))) {
            best = place.number;
            bestCount = place.count;
        }
    }
    return best;
}

// The directory with the same path inside of the kept one, -1 if it does not exist
int DuplicateDirs::mappedDir(int dir, QHash<int, int> &mapped) const
{
    if (mapped.contains(dir) == true) {
        return mapped.value(dir);
    }
    int found = mappedDir(dirs.at(dir).parent, mapped);
    if (found >= 0) {
        found = childNumbers.value(pairKey(found, dirs.at(dir).name), -1);
    }
    mapped.insert(dir, found);
    return found;
}

// The file with the same path inside of the kept directory, -1 if it does not exist
int DuplicateDirs::counterpartOf(int file, int kept, QHash<int, int> &mapped) const
{
    int dir = mappedDir(files.at(file).dir, mapped);
    if (dir < 0) {
        return -1;
    }
    // The files of a directory are sorted by the number of their name
    int low = dirs.at(dir).firstFile;
    int high = low + dirs.at(dir).directFiles;
    while (low < high) {
        int middle = (low + high) / 2;
        if (files.at(middle).name < files.at(file).name) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    int end = dirs.at(dir).firstFile + dirs.at(dir).directFiles;
    if ((low < end) and (files.at(low).name == files.at(file).name) and (shownOfFile.at(low) == kept)) {
        return low;
    }
    return -1;
}

bool DuplicateDirs::isToDelete(int file) const
{
    return (files.at(file).duplicate == true) and (shown.at(shownOfFile.at(file)).deleteFrom == true);
}

DuplicateDirs::Summary DuplicateDirs::summary() const
{
    Summary result;
    QList<int> staying;
    staying.fill(0, contentCount);
    for (int i = 0; i < files.size(); i++) {
        result.files++;
        if (isToDelete(i) == true) {
            result.toDelete++;
            result.sizeToDelete += files.at(i).size;
        } else if (files.at(i).size > 0) {
            staying[files.at(i).content]++;
        }
    }
    for (int count : staying) {
        if (count > 1) {
            result.otherDuplicates += count - 1;
        }
    }
    return result;
}

bool DuplicateDirs::save(QString keepName, QString deleteName)
{
    problem.clear();

    // To be safe checked once more: a copy of every deleted file has to stay
    QList<bool> stays;
    stays.fill(false, contentCount);
    for (int i = 0; i < files.size(); i++) {
        if ((isToDelete(i) == false) and (files.at(i).uncertain == false)) {
            stays[files.at(i).content] = true;
        }
    }
    for (int i = 0; i < files.size(); i++) {
        if ((isToDelete(i) == true) and (stays.at(files.at(i).content) == false)) {
            problem = tr("Nothing was saved, no duplicate of this file would be left: ") + collectionText(pathOf(i));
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
        } else if (isToDelete(file) == true) {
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

QString DuplicateDirs::pathText(int dir) const
{
    QByteArray path = dirs.at(dir).shownPath;
    if (path.isEmpty() == true) {
        return ".";
    }
    if ((path.size() == 2) and (path.at(1) == ':')) {
        return collectionText(path) + "\\";
    }
    return collectionText(path);
}

QString DuplicateDirs::dirText(int number) const
{
    const ShownDir &shownDir = shown.at(number);
    const Dir &dir = dirs.at(shownDir.dir);
    QString text = pathText(shownDir.dir);
    bool hasSubdirs = (dir.endFile > dir.firstFile + dir.directFiles);
    if ((onlyTopDirs == true) and (shownDir.whole == false) and (hasSubdirs == true)) {
        text = tr("%1 (without subdirectories)").arg(text);
    }
    return text;
}

QString DuplicateDirs::fileText(int number, int file) const
{
    return collectionText(pathInside(pathOf(file), dirs.at(shown.at(number).dir).shownPath));
}

qint64 DuplicateDirs::fileSize(int file) const
{
    return files.at(file).size;
}

QDateTime DuplicateDirs::changeTime(int file)
{
    if (changeTimes.contains(file) == true) {
        return changeTimes.value(file);
    }
    QDateTime time;
    QByteArray path = pathOf(file);
    if ((readDates == false) or (isFullPath(path) == false)) {
        return time;
    }
    QFileInfo info(collectionText(path));
    if ((info.isFile() == true) and (info.size() == files.at(file).size)) {
        time = info.lastModified();
    }
    changeTimes.insert(file, time);
    return time;
}

int DuplicateDirs::treeDir(int number) const
{
    return shown.at(number).dir;
}

int DuplicateDirs::parentDir(int dir) const
{
    return dirs.at(dir).parent;
}

QString DuplicateDirs::nameText(int dir) const
{
    if (dirs.at(dir).parent < 0) {
        return pathText(dir);
    }
    return collectionText(pathInside(dirs.at(dir).shownPath, dirs.at(dirs.at(dir).parent).shownPath));
}

bool DuplicateDirs::isDirBefore(int dir, int other) const
{
    // With the slash it is a directory and has no extension. In this order it comes before its subdirectories.
    QByteArray key = sortKey(dirs.at(dir).key + "/", FilesFirst);
    QByteArray otherKey = sortKey(dirs.at(other).key + "/", FilesFirst);
    return key < otherKey;
}

bool DuplicateDirs::isReference(int dir) const
{
    return referenceKeys.contains(dirs.at(dir).key);
}

void DuplicateDirs::setReferences(QList<int> chosen)
{
    referenceKeys.clear();
    for (int dir : chosen) {
        referenceKeys.insert(dirs.at(dir).key);
    }
}

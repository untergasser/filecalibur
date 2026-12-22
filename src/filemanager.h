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

#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <QByteArrayList>
#include <QCoreApplication>
#include <QHash>
#include <QList>
#include <QSet>
#include <QStringList>

#include "collection.h"
#include "pathconflicts.h"

// Holds the files of a plus list (files to keep) and of a minus list (files to delete). The user
// moves files and folders between them, at the end both lists are saved. Copies are files with
// the same size and hash. The same path twice is one file, and empty files have no copies.
class FileManager
{
    Q_DECLARE_TR_FUNCTIONS(FileManager)

public:
    enum State { Plus, Minus };
    // Green: plus, no other copy is on the plus list. Blue: plus, another copy is also on the
    // plus list. Grey: minus, a copy stays on the plus list. Red: minus, no copy stays.
    enum Color { Green, Blue, Grey, Red };
    enum Order { InFiles, ByPath, BySize };

    struct Summary
    {
        int plusFiles = 0;
        qint64 plusSize = 0;
        int minusFiles = 0;
        qint64 minusSize = 0;
        int blueFiles = 0;
        int redFiles = 0;
        qint64 redSize = 0;
    };

    FileManager();

    // The second list is optional and has the other state. A path in both lists is a plus file,
    // because keeping is safe. Entries outdated by a decision of the user are left out.
    bool read(QString firstName, State firstState, QString secondName, QString hashType,
              const PathConflicts &conflicts);
    // Every entry goes to the list of its file, the same line only once. The comments go to
    // both lists. An empty list is not written, then its name can be empty. The plus list
    // is written first.
    bool save(QString plusName, QString minusName);
    QString errorText() const;
    QStringList hashNames() const;

    int fileCount() const;
    State state(int file) const;
    Color color(int file) const;
    qint64 size(int file) const;
    // In the order of hashNames()
    QByteArray hash(int file, int column) const;
    QString pathText(int file) const;
    QString nameText(int file) const;
    // Counted from 1 over both lists in the order they were read
    int number(int file) const;
    bool hasCopies(int file) const;
    // The other files with the same content, first those on the plus list, each part sorted by path
    QList<int> copiesOf(int file) const;
    QList<int> order(Order kind) const;

    // Folder 0 is the top. Inside a folder first the folders, then the files, both sorted by name.
    int folderCount() const;
    // -1 for the top
    int parentFolder(int folder) const;
    QList<int> subfolders(int folder) const;
    // Only the files directly in the folder
    QList<int> filesIn(int folder) const;
    int folderOf(int file) const;
    // The place in the parent folder, the folders come first
    int rowOf(int file) const;
    int folderRow(int folder) const;
    QString folderName(int folder) const;
    qint64 folderSize(int folder) const;
    QList<int> filesBelow(int folder) const;
    // True if a file in it or below has copies
    bool hasCopiesBelow(int folder) const;
    // The color of all files below, -1 if they differ or there are none
    int folderColor(int folder) const;
    // Plus or Minus if all files below have it, -1 otherwise
    int folderState(int folder) const;

    // Each change is one step for undo()
    void setState(const QList<int> &chosen, State wanted);
    // "+ (del doub)": the chosen files get +, their copies outside of them get -
    void keepAndDeleteCopies(const QList<int> &chosen);
    bool canUndo() const;
    // Returns the files of the step that was taken back
    QList<int> undo();

    Summary summary() const;

private:
    struct File
    {
        int line = 0;
        int pathStart = 0;
        // Unique for empty files and for files with different contents under the same path
        int content = 0;
        qint64 size = 0;
        State state = Plus;
        Color color = Green;
        int folder = 0;
        int row = 0;
        QByteArray name;
        bool uncertain = false;
    };

    struct Folder
    {
        QByteArray key;
        QByteArray name;
        int parent = -1;
        int row = 0;
        QList<int> folders;
        QList<int> files;
        qint64 size = 0;
        int filesBelow = 0;
        int copiesBelow = 0;
        // The number of files below for each Color
        int colors[4] = {0, 0, 0, 0};
    };

    struct Change
    {
        int file = 0;
        State before = Plus;
    };

    bool readList(CollectionReader &input, State listState, const PathConflicts &conflicts,
                  QHash<QByteArray, int> &contents, QHash<QByteArray, int> &fileOfPath, PathStyle &style);
    QByteArray pathOf(int file) const;
    void sortByPath(QList<int> &chosen) const;
    void buildContents(int contentCount);
    int childFolder(int parent, QByteArray key, QByteArray name);
    void buildFolders();
    Color colorFor(int file) const;
    void setColor(int file, Color wanted);
    void changeState(int file, State wanted, QList<Change> &step, QSet<int> &touched);
    void updateColors(const QSet<int> &touched);

    CollectionReader first;
    CollectionReader second;
    bool hasSecond;
    QString hashToUse;
    QString problem;

    QByteArrayList lines;
    // -1 for comments
    QList<int> fileOfLine;
    QList<File> files;
    // The files of each content, and how many of them are on the plus list
    QList<QList<int>> contentFiles;
    QList<int> plusCopies;
    QList<Folder> folders;
    QHash<QByteArray, int> folderOfKey;
    QList<QList<Change>> steps;
};

#endif // FILEMANAGER_H

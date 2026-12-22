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

#ifndef FILEMANAGERMODELS_H
#define FILEMANAGERMODELS_H

#include <QAbstractItemModel>
#include <QAbstractTableModel>
#include <QColor>
#include <QCoreApplication>
#include <QIcon>
#include <QVariant>

#include "filemanager.h"

// Both views start with these columns, a click on them changes the file or folder
enum FileManagerColumn { PlusColumn = 0, MinusColumn = 1, KeepColumn = 2 };

// The colors, the columns in front and the tooltip with the copies are the same in the list and the tree
class FileManagerLook
{
    Q_DECLARE_TR_FUNCTIONS(FileManagerLook)

public:
    // An invalid color for -1
    static QColor color(int color);
    // state is -1 for a folder with plus and minus files
    static QVariant buttonData(int column, int state, bool hasCopies, int role);
    static QString buttonHeader(int column);
    static QString copiesToolTip(const FileManager *manager, int file);

private:
    static QString copiesPart(const FileManager *manager, const QList<int> &copies);
};

// The files as a list. Number and size come first, then all hashes, the path is the last column.
class FileManagerListModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    explicit FileManagerListModel(FileManager *found, QObject *parent = nullptr);

    void setOrder(FileManager::Order kind);
    int fileAt(int row) const;
    int rowOf(int file) const;
    int fileColumn() const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    FileManager *manager;
    QStringList hashes;
    QList<int> rows;
    QList<int> rowOfFile;
};

// The folders and files as a tree like in the Explorer. The top folder of FileManager is not shown.
class FileManagerTreeModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    static const int NameColumn = 3;
    static const int SizeColumn = 4;

    explicit FileManagerTreeModel(FileManager *found, QObject *parent = nullptr);

    // -1 if it is no file
    int fileOf(const QModelIndex &index) const;
    // -1 if it is no folder
    int folderOf(const QModelIndex &index) const;
    QModelIndex indexOfFile(int file, int column) const;

    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    // Folders and files share the ids, the lowest bit tells them apart
    static quintptr folderId(int folder);
    static quintptr fileId(int file);
    QVariant fileData(int file, int column, int role) const;
    QVariant folderData(int folder, int column, int role) const;

    FileManager *manager;
    QIcon folderIcon;
    QIcon fileIcon;
};

#endif // FILEMANAGERMODELS_H

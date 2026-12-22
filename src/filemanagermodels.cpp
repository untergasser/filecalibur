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

#include "filemanagermodels.h"

#include <QApplication>
#include <QBrush>
#include <QFont>
#include <QLocale>
#include <QStyle>

// A file can have thousands of copies, the tooltip shows only the first ones
static const int maxCopiesShown = 20;

// In the list the size and the hashes come after the columns in front
static const int sizeColumn = 3;
static const int firstHashColumn = 4;

QColor FileManagerLook::color(int color)
{
    if (color == FileManager::Green) {
        return QColor(0, 120, 0);
    }
    if (color == FileManager::Blue) {
        return QColor(0, 70, 210);
    }
    if (color == FileManager::Grey) {
        return QColor(128, 128, 128);
    }
    if (color == FileManager::Red) {
        return QColor(200, 0, 0);
    }
    return QColor();
}

// The + or - that applies is bold, the other one is pale
QVariant FileManagerLook::buttonData(int column, int state, bool hasCopies, int role)
{
    bool isPlus = (state == FileManager::Plus);
    bool isMinus = (state == FileManager::Minus);
    bool isActive = ((column == PlusColumn) and (isPlus == true)) or ((column == MinusColumn) and (isMinus == true));
    bool isPale = ((column == PlusColumn) and (isMinus == true)) or ((column == MinusColumn) and (isPlus == true));
    if (role == Qt::DisplayRole) {
        if (column == PlusColumn) {
            return QString("+");
        }
        if (column == MinusColumn) {
            return QString("-");
        }
        if (hasCopies == true) {
            return tr("+ (del dups)");
        }
        return QVariant();
    }
    if ((role == Qt::FontRole) and (isActive == true)) {
        QFont font;
        font.setBold(true);
        return font;
    }
    if ((role == Qt::ForegroundRole) and (isPale == true)) {
        return QBrush(QColor(190, 190, 190));
    }
    if (role == Qt::TextAlignmentRole) {
        return int(Qt::AlignCenter);
    }
    if (role == Qt::ToolTipRole) {
        if (column == PlusColumn) {
            return tr("Keep");
        }
        if (column == MinusColumn) {
            return tr("Put on the list to delete");
        }
        if (hasCopies == true) {
            return tr("Keep and put the duplicates on the list to delete");
        }
    }
    return QVariant();
}

QString FileManagerLook::buttonHeader(int column)
{
    if (column == PlusColumn) {
        return QString("+");
    }
    if (column == MinusColumn) {
        return QString("-");
    }
    return QString();
}

QString FileManagerLook::copiesPart(const FileManager *manager, const QList<int> &copies)
{
    QString text;
    for (int i = 0; (i < copies.size()) and (i < maxCopiesShown); i++) {
        int other = copies.at(i);
        text += "<br><span style=\"white-space:pre; color:" + color(manager->color(other)).name() + "\">";
        text += manager->pathText(other).toHtmlEscaped() + "</span>";
    }
    if (copies.size() > maxCopiesShown) {
        text += "<br>" + tr("... and %1 more").arg(copies.size() - maxCopiesShown).toHtmlEscaped();
    }
    return text;
}

// The copies on the plus list on top, those on the minus list below
QString FileManagerLook::copiesToolTip(const FileManager *manager, int file)
{
    QList<int> kept;
    QList<int> deleted;
    for (int other : manager->copiesOf(file)) {
        if (manager->state(other) == FileManager::Plus) {
            kept << other;
        } else {
            deleted << other;
        }
    }
    QString text = "<b>" + tr("Other duplicates:").toHtmlEscaped() + "</b>";
    text += copiesPart(manager, kept);
    text += copiesPart(manager, deleted);
    return text;
}

FileManagerListModel::FileManagerListModel(FileManager *found, QObject *parent) :
    QAbstractTableModel(parent)
{
    manager = found;
    hashes = manager->hashNames();
    setOrder(FileManager::InFiles);
}

void FileManagerListModel::setOrder(FileManager::Order kind)
{
    beginResetModel();
    rows = manager->order(kind);
    rowOfFile.fill(0, rows.size());
    for (int row = 0; row < rows.size(); row++) {
        rowOfFile[rows.at(row)] = row;
    }
    endResetModel();
}

int FileManagerListModel::fileAt(int row) const
{
    return rows.at(row);
}

int FileManagerListModel::rowOf(int file) const
{
    return rowOfFile.at(file);
}

int FileManagerListModel::fileColumn() const
{
    return firstHashColumn + hashes.size();
}

int FileManagerListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid() == true) {
        return 0;
    }
    return rows.size();
}

int FileManagerListModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid() == true) {
        return 0;
    }
    return fileColumn() + 1;
}

QVariant FileManagerListModel::data(const QModelIndex &index, int role) const
{
    if (index.isValid() == false) {
        return QVariant();
    }
    int file = rows.at(index.row());
    int column = index.column();
    if (column <= KeepColumn) {
        return FileManagerLook::buttonData(column, manager->state(file), manager->hasCopies(file), role);
    }
    if (role == Qt::DisplayRole) {
        if (column == sizeColumn) {
            return QString::number(manager->size(file));
        }
        if (column == fileColumn()) {
            return manager->pathText(file);
        }
        return QString::fromLatin1(manager->hash(file, column - firstHashColumn));
    }
    if (role == Qt::ForegroundRole) {
        return QBrush(FileManagerLook::color(manager->color(file)));
    }
    if (role == Qt::TextAlignmentRole) {
        return int(Qt::AlignLeft | Qt::AlignVCenter);
    }
    if ((role == Qt::ToolTipRole) and (manager->hasCopies(file) == true)) {
        return FileManagerLook::copiesToolTip(manager, file);
    }
    return QVariant();
}

QVariant FileManagerListModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole) {
        return QVariant();
    }
    // The number of the file stays the same in every order
    if (orientation == Qt::Vertical) {
        return QString::number(manager->number(rows.at(section)));
    }
    if (section <= KeepColumn) {
        return FileManagerLook::buttonHeader(section);
    }
    if (section == sizeColumn) {
        return tr("Size");
    }
    if (section == fileColumn()) {
        return tr("File");
    }
    return hashes.at(section - firstHashColumn);
}

FileManagerTreeModel::FileManagerTreeModel(FileManager *found, QObject *parent) :
    QAbstractItemModel(parent)
{
    manager = found;
    folderIcon = QApplication::style()->standardIcon(QStyle::SP_DirIcon);
    fileIcon = QApplication::style()->standardIcon(QStyle::SP_FileIcon);
}

quintptr FileManagerTreeModel::folderId(int folder)
{
    return quintptr(folder) * 2;
}

quintptr FileManagerTreeModel::fileId(int file)
{
    return quintptr(file) * 2 + 1;
}

int FileManagerTreeModel::fileOf(const QModelIndex &index) const
{
    if ((index.isValid() == false) or (index.internalId() % 2 == 0)) {
        return -1;
    }
    return int(index.internalId() / 2);
}

int FileManagerTreeModel::folderOf(const QModelIndex &index) const
{
    if ((index.isValid() == false) or (index.internalId() % 2 == 1)) {
        return -1;
    }
    return int(index.internalId() / 2);
}

QModelIndex FileManagerTreeModel::indexOfFile(int file, int column) const
{
    return createIndex(manager->rowOf(file), column, fileId(file));
}

QModelIndex FileManagerTreeModel::index(int row, int column, const QModelIndex &parent) const
{
    if ((row < 0) or (column < 0) or (column >= columnCount())) {
        return QModelIndex();
    }
    int folder = 0;
    if (parent.isValid() == true) {
        folder = folderOf(parent);
        if (folder < 0) {
            return QModelIndex();
        }
    }
    QList<int> inside = manager->subfolders(folder);
    if (row < inside.size()) {
        return createIndex(row, column, folderId(inside.at(row)));
    }
    QList<int> here = manager->filesIn(folder);
    int place = row - inside.size();
    if (place >= here.size()) {
        return QModelIndex();
    }
    return createIndex(row, column, fileId(here.at(place)));
}

QModelIndex FileManagerTreeModel::parent(const QModelIndex &child) const
{
    if (child.isValid() == false) {
        return QModelIndex();
    }
    int above = 0;
    int file = fileOf(child);
    if (file >= 0) {
        above = manager->folderOf(file);
    } else {
        above = manager->parentFolder(folderOf(child));
    }
    // The top folder is not shown
    if (above <= 0) {
        return QModelIndex();
    }
    return createIndex(manager->folderRow(above), 0, folderId(above));
}

int FileManagerTreeModel::rowCount(const QModelIndex &parent) const
{
    if (parent.column() > 0) {
        return 0;
    }
    int folder = 0;
    if (parent.isValid() == true) {
        folder = folderOf(parent);
        if (folder < 0) {
            return 0;
        }
    }
    return manager->subfolders(folder).size() + manager->filesIn(folder).size();
}

int FileManagerTreeModel::columnCount(const QModelIndex &) const
{
    return SizeColumn + 1;
}

QVariant FileManagerTreeModel::data(const QModelIndex &index, int role) const
{
    if (index.isValid() == false) {
        return QVariant();
    }
    int file = fileOf(index);
    if (file >= 0) {
        return fileData(file, index.column(), role);
    }
    return folderData(folderOf(index), index.column(), role);
}

QVariant FileManagerTreeModel::fileData(int file, int column, int role) const
{
    if (column <= KeepColumn) {
        return FileManagerLook::buttonData(column, manager->state(file), manager->hasCopies(file), role);
    }
    if (role == Qt::DisplayRole) {
        if (column == NameColumn) {
            return manager->nameText(file);
        }
        return QLocale().formattedDataSize(manager->size(file));
    }
    if ((role == Qt::DecorationRole) and (column == NameColumn)) {
        return fileIcon;
    }
    if (role == Qt::ForegroundRole) {
        return QBrush(FileManagerLook::color(manager->color(file)));
    }
    if ((role == Qt::ToolTipRole) and (manager->hasCopies(file) == true)) {
        return FileManagerLook::copiesToolTip(manager, file);
    }
    return QVariant();
}

QVariant FileManagerTreeModel::folderData(int folder, int column, int role) const
{
    if (column <= KeepColumn) {
        return FileManagerLook::buttonData(column, manager->folderState(folder), manager->hasCopiesBelow(folder), role);
    }
    if (role == Qt::DisplayRole) {
        if (column == NameColumn) {
            return manager->folderName(folder);
        }
        return QLocale().formattedDataSize(manager->folderSize(folder));
    }
    if ((role == Qt::DecorationRole) and (column == NameColumn)) {
        return folderIcon;
    }
    // Only if all files below have the same color
    if (role == Qt::ForegroundRole) {
        QColor shared = FileManagerLook::color(manager->folderColor(folder));
        if (shared.isValid() == true) {
            return QBrush(shared);
        }
    }
    return QVariant();
}

QVariant FileManagerTreeModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if ((role != Qt::DisplayRole) or (orientation != Qt::Horizontal)) {
        return QVariant();
    }
    if (section <= KeepColumn) {
        return FileManagerLook::buttonHeader(section);
    }
    if (section == NameColumn) {
        return tr("Name");
    }
    return tr("Size");
}

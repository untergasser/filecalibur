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

#ifndef DIALOGHASHTYPES_H
#define DIALOGHASHTYPES_H

#include <QDialog>
#include <QStringList>
#include <QTreeWidget>

namespace Ui {
class DialogHashTypes;
}

// The user selects which hashes are calculated
class DialogHashTypes : public QDialog
{
    Q_OBJECT

public:
    explicit DialogHashTypes(QStringList selected, QWidget *parent = 0);
    ~DialogHashTypes();

    QStringList selectedNames() const;

private slots:
    void on_treeHashes_itemChanged(QTreeWidgetItem *item, int column);

private:
    Ui::DialogHashTypes *ui;
};

#endif // DIALOGHASHTYPES_H

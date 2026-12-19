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

#include "dialoghashtypes.h"
#include "ui_dialoghashtypes.h"
#include "hashtypes.h"

#include <QPushButton>

DialogHashTypes::DialogHashTypes(QStringList selected, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogHashTypes)
{
    ui->setupUi(this);
    ui->treeHashes->blockSignals(true);
    for (const HashType &hash : knownHashes()) {
        QTreeWidgetItem *item = new QTreeWidgetItem(ui->treeHashes);
        item->setText(0, hash.label);
        item->setData(0, Qt::UserRole, hash.name);
        item->setText(1, HashProgram::label("rhash"));
        if (hash.isInHashdeep == true) {
            item->setText(1, HashProgram::label("hashdeep") + ", " + HashProgram::label("rhash"));
        }
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(0, Qt::Unchecked);
        if (selected.contains(hash.name) == true) {
            item->setCheckState(0, Qt::Checked);
        }
    }
    ui->treeHashes->resizeColumnToContents(0);
    ui->treeHashes->blockSignals(false);
    on_treeHashes_itemChanged(nullptr, 0);
}

DialogHashTypes::~DialogHashTypes()
{
    delete ui;
}

QStringList DialogHashTypes::selectedNames() const
{
    QStringList names;
    for (int i = 0; i < ui->treeHashes->topLevelItemCount(); i++) {
        QTreeWidgetItem *item = ui->treeHashes->topLevelItem(i);
        if (item->checkState(0) == Qt::Checked) {
            names << item->data(0, Qt::UserRole).toString();
        }
    }
    return names;
}

void DialogHashTypes::on_treeHashes_itemChanged(QTreeWidgetItem *, int)
{
    // Without any hash no list is possible
    ui->buttonBox->button(QDialogButtonBox::Ok)->setEnabled(selectedNames().isEmpty() == false);
}

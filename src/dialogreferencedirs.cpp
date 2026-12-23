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

#include "dialogreferencedirs.h"
#include "ui_dialogreferencedirs.h"

#include <algorithm>

DialogReferenceDirs::DialogReferenceDirs(DuplicateDirs *found, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogReferenceDirs)
{
    ui->setupUi(this);
    dirs = found;
    ui->treeChanges->header()->setSectionResizeMode(QHeaderView::Stretch);

    ui->treeReferences->blockSignals(true);
    QList<int> groupDirs;
    for (int group = 0; group < dirs->groupCount(); group++) {
        groupDirs << dirs->treeDir(dirs->keptDir(group));
        for (int number : dirs->otherDirs(group)) {
            groupDirs << dirs->treeDir(number);
        }
    }
    std::sort(groupDirs.begin(), groupDirs.end(), [found](int first, int second) {
        return found->isDirBefore(first, second);
    });
    for (int dir : groupDirs) {
        itemOfDir(dir);
    }
    for (auto entry = items.constBegin(); entry != items.constEnd(); ++entry) {
        if (dirs->isReference(entry.key()) == true) {
            entry.value()->setCheckState(0, Qt::Checked);
        }
    }
    ui->treeReferences->expandAll();
    ui->treeReferences->blockSignals(false);

    waitForTicks.setSingleShot(true);
    connect(&waitForTicks, SIGNAL(timeout()), this, SLOT(showChanges()));
    showChanges();
}

DialogReferenceDirs::~DialogReferenceDirs()
{
    delete ui;
}

// Only directories of the groups and those above them can be ticked, others change nothing
QTreeWidgetItem *DialogReferenceDirs::itemOfDir(int dir)
{
    if (items.contains(dir) == true) {
        return items.value(dir);
    }
    QTreeWidgetItem *item = new QTreeWidgetItem();
    item->setText(0, dirs->nameText(dir));
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable | Qt::ItemIsAutoTristate);
    item->setCheckState(0, Qt::Unchecked);
    int parent = dirs->parentDir(dir);
    if (parent < 0) {
        ui->treeReferences->addTopLevelItem(item);
    } else {
        itemOfDir(parent)->addChild(item);
    }
    items.insert(dir, item);
    return item;
}

bool DialogReferenceDirs::isTicked(int number) const
{
    return items.value(dirs->treeDir(number))->checkState(0) == Qt::Checked;
}

int DialogReferenceDirs::newChoice(int group) const
{
    int kept = dirs->keptDir(group);
    if (isTicked(kept) == true) {
        return kept;
    }
    int best = -1;
    for (int number : dirs->otherDirs(group)) {
        if (isTicked(number) == false) {
            continue;
        }
        if ((best < 0) or (dirs->isBetterToKeep(number, best) == true)) {
            best = number;
        }
    }
    if (best < 0) {
        return kept;
    }
    return best;
}

QList<int> DialogReferenceDirs::references() const
{
    QList<int> found;
    for (auto entry = items.constBegin(); entry != items.constEnd(); ++entry) {
        if (entry.value()->checkState(0) == Qt::Checked) {
            found << entry.key();
        }
    }
    return found;
}

void DialogReferenceDirs::on_treeReferences_itemChanged(QTreeWidgetItem *, int)
{
    waitForTicks.start(0);
}

void DialogReferenceDirs::on_radioAll_toggled(bool)
{
    showChanges();
}

void DialogReferenceDirs::showChanges()
{
    int changes = 0;
    QList<QTreeWidgetItem *> rows;
    for (int group = 0; group < dirs->groupCount(); group++) {
        int kept = dirs->keptDir(group);
        int number = newChoice(group);
        if (number != kept) {
            changes++;
        } else if (ui->radioChanges->isChecked() == true) {
            continue;
        }
        QTreeWidgetItem *row = new QTreeWidgetItem();
        row->setText(0, dirs->dirText(kept));
        row->setToolTip(0, row->text(0));
        row->setText(1, dirs->dirText(number));
        row->setToolTip(1, row->text(1));
        if (number != kept) {
            QFont bold = row->font(1);
            bold.setBold(true);
            row->setFont(1, bold);
        }
        rows << row;
    }
    ui->treeChanges->clear();
    ui->treeChanges->addTopLevelItems(rows);
    ui->labelChanges->setText(tr("Changes by the reference directories: %1 of %n groups", nullptr, dirs->groupCount())
                              .arg(QString::number(changes)));
}

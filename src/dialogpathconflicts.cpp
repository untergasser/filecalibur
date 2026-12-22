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

#include "dialogpathconflicts.h"
#include "ui_dialogpathconflicts.h"

#include <QDateTime>
#include <QFileInfo>
#include <QLocale>
#include <QProgressDialog>
#include <QPushButton>

DialogPathConflicts::DialogPathConflicts(PathConflicts *found, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogPathConflicts)
{
    ui->setupUi(this);
    conflicts = found;
    QHeaderView *header = ui->treeConflicts->header();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    header->setSectionResizeMode(3, QHeaderView::Interactive);
    header->resizeSection(3, 250);

    ui->treeConflicts->blockSignals(true);
    QList<QTreeWidgetItem *> items;
    for (const PathConflicts::Conflict &conflict : conflicts->conflicts) {
        QTreeWidgetItem *top = new QTreeWidgetItem();
        top->setText(0, collectionText(conflict.path));
        top->setToolTip(0, top->text(0));
        for (const PathConflicts::Entry &entry : conflict.entries) {
            QTreeWidgetItem *item = new QTreeWidgetItem(top);
            QByteArray hashes = entry.content.mid(entry.content.indexOf(',') + 1);
            hashes.chop(1);
            item->setText(0, entry.origin);
            item->setText(1, QLocale().toString(entry.size));
            item->setText(3, QString::fromLatin1(hashes));
            item->setToolTip(3, item->text(3));
            item->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(0, Qt::Unchecked);
            if (top->indexOfChild(item) == conflict.chosen) {
                item->setCheckState(0, Qt::Checked);
            }
        }
        items << top;
    }
    ui->treeConflicts->addTopLevelItems(items);
    ui->treeConflicts->expandAll();
    ui->treeConflicts->blockSignals(false);
    readDisk();
    showOpen();
}

DialogPathConflicts::~DialogPathConflicts()
{
    delete ui;
}

bool DialogPathConflicts::solve(PathConflicts &conflicts, QStringList fileNames, QStringList listNames, QWidget *parent)
{
    PathConflicts found;
    for (const QString &fileName : fileNames) {
        CollectionReader input;
        input.open(fileName);
        while (input.readLine() == true) {
            if (input.isComment() == false) {
                found.note(input);
            }
        }
        if (input.errorText().isEmpty() == false) {
            return true;
        }
    }
    if (found.isFound() == false) {
        conflicts = found;
        return true;
    }

    for (int i = 0; i < fileNames.size(); i++) {
        CollectionReader input;
        input.open(fileNames.at(i));
        while (input.readLine() == true) {
            if (input.isComment() == true) {
                continue;
            }
            QString origin = tr("Line %1").arg(input.currentLineNumber());
            if (listNames.isEmpty() == false) {
                origin = listNames.at(i) + ", " + origin;
            }
            found.collect(input, origin);
        }
    }
    found.takeDecisionsFrom(conflicts);
    if (found.openDecisions() > 0) {
        DialogPathConflicts question(&found, parent);
        if (question.exec() != QDialog::Accepted) {
            return false;
        }
    }
    conflicts = found;
    return true;
}

// The file on the disk can show which entry is right
void DialogPathConflicts::readDisk()
{
    QProgressDialog progress(tr("Looking for the files on the disk..."), tr("Skip"), 0, conflicts->conflicts.size(), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(1000);
    ui->treeConflicts->blockSignals(true);
    for (int i = 0; i < conflicts->conflicts.size(); i++) {
        progress.setValue(i);
        diskSizes << -1;
        QByteArray path = conflicts->conflicts.at(i).path;
        if ((isFullPath(path) == false) or (progress.wasCanceled() == true)) {
            continue;
        }
        QTreeWidgetItem *top = ui->treeConflicts->topLevelItem(i);
        QFileInfo info(collectionText(path));
        if (info.isFile() == false) {
            top->setText(3, tr("not on the disk"));
            continue;
        }
        diskSizes[i] = info.size();
        top->setText(1, QLocale().toString(info.size()));
        top->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
        top->setText(2, QLocale().toString(info.lastModified(), QLocale::ShortFormat));
        top->setText(3, tr("now on the disk"));
    }
    progress.setValue(conflicts->conflicts.size());
    ui->treeConflicts->blockSignals(false);
}

// Only one entry of a file can be ticked, -1 for none
void DialogPathConflicts::choose(int number, int entry)
{
    conflicts->conflicts[number].chosen = entry;
    ui->treeConflicts->blockSignals(true);
    QTreeWidgetItem *top = ui->treeConflicts->topLevelItem(number);
    for (int i = 0; i < top->childCount(); i++) {
        if (i == entry) {
            top->child(i)->setCheckState(0, Qt::Checked);
        } else {
            top->child(i)->setCheckState(0, Qt::Unchecked);
        }
    }
    ui->treeConflicts->blockSignals(false);
}

void DialogPathConflicts::on_treeConflicts_itemChanged(QTreeWidgetItem *item, int column)
{
    QTreeWidgetItem *top = item->parent();
    if ((column != 0) or (top == nullptr)) {
        return;
    }
    int entry = -1;
    if (item->checkState(0) == Qt::Checked) {
        entry = top->indexOfChild(item);
    }
    choose(ui->treeConflicts->indexOfTopLevelItem(top), entry);
    showOpen();
}

void DialogPathConflicts::on_pushButtonFirst_clicked()
{
    for (int i = 0; i < conflicts->conflicts.size(); i++) {
        choose(i, 0);
    }
    showOpen();
}

void DialogPathConflicts::on_pushButtonLast_clicked()
{
    for (int i = 0; i < conflicts->conflicts.size(); i++) {
        choose(i, conflicts->conflicts.at(i).entries.size() - 1);
    }
    showOpen();
}

void DialogPathConflicts::on_pushButtonDisk_clicked()
{
    for (int i = 0; i < conflicts->conflicts.size(); i++) {
        int fitting = -1;
        int count = 0;
        const QList<PathConflicts::Entry> entries = conflicts->conflicts.at(i).entries;
        for (int j = 0; j < entries.size(); j++) {
            if (entries.at(j).size == diskSizes.at(i)) {
                fitting = j;
                count++;
            }
        }
        // With the same size in several entries the disk does not show which one is right
        if (count == 1) {
            choose(i, fitting);
        }
    }
    showOpen();
}

void DialogPathConflicts::showOpen()
{
    int open = conflicts->openDecisions();
    int total = static_cast<int>(conflicts->conflicts.size());
    ui->labelOpen->setText(tr("%1 of %Ln files still need a decision.", nullptr, total)
                           .arg(QLocale().toString(open)));
    ui->buttonBox->button(QDialogButtonBox::Ok)->setEnabled(open == 0);
}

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

#include "dialogduplicatesbynumber.h"
#include "ui_dialogduplicatesbynumber.h"
#include "dialoghelper.h"
#include "dialogpathconflicts.h"

#include <QLocale>

static QString numberText(qint64 number)
{
    return QLocale().toString(number);
}

DialogDuplicatesByNumber::DialogDuplicatesByNumber(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogDuplicatesByNumber)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    this->setWindowFlags(this->windowFlags() | Qt::WindowMaximizeButtonHint);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
    duplicates = nullptr;

    ui->buttonBox->button(QDialogButtonBox::Save)->setText(tr("Save Both Lists"));
    ui->buttonBox->button(QDialogButtonBox::Close)->setText(tr("Close"));
    // The file name is the last column, because its length varies
    ui->treeGroups->header()->setStretchLastSection(true);
    ui->treeGroups->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    clearResult();
}

DialogDuplicatesByNumber::~DialogDuplicatesByNumber()
{
    delete duplicates;
    delete ui;
}

bool DialogDuplicatesByNumber::isDiscardAllowed()
{
    bool hasDecisions = (duplicates != nullptr) and (duplicates->canUndo() == true);
    return (hasDecisions == false) or (mayDiscardDecisions(this) == true);
}

// Called by the button, the Esc key and the close button of the window
void DialogDuplicatesByNumber::reject()
{
    if (isDiscardAllowed() == true) {
        QDialog::reject();
    }
}

void DialogDuplicatesByNumber::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogDuplicatesByNumber::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogDuplicatesByNumber::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogDuplicatesByNumber::on_pushButtonKeepFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditKeepFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogDuplicatesByNumber::on_pushButtonDeleteFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditDeleteFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

// The result of another list must not be saved by mistake
void DialogDuplicatesByNumber::on_lineEditLoadFile_textChanged(const QString &text)
{
    showHashes(ui->comboHash, QStringList() << text);
    clearResult();
    conflicts = PathConflicts();
}

void DialogDuplicatesByNumber::clearResult()
{
    delete duplicates;
    duplicates = nullptr;
    ui->treeGroups->clear();
    ui->labelSummary->clear();
    ui->pushButtonSearch->setDefault(true);
    ui->buttonBox->button(QDialogButtonBox::Save)->setEnabled(false);
    showButtons();
}

void DialogDuplicatesByNumber::on_pushButtonSearch_clicked()
{
    if (ui->lineEditLoadFile->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }
    if (isDiscardAllowed() == false) {
        return;
    }

    QString hashToUse = ui->comboHash->currentData().toString();

    DuplicatesByNumber *found = new DuplicatesByNumber();
    bool isRead = found->open(ui->lineEditLoadFile->text(), hashToUse);
    if (isRead == true) {
        if (DialogPathConflicts::solve(conflicts, QStringList() << ui->lineEditLoadFile->text(), QStringList(), this) == false) {
            delete found;
            return;
        }
        QApplication::setOverrideCursor(Qt::WaitCursor);
        isRead = found->read(conflicts);
        QApplication::restoreOverrideCursor();
    }
    clearResult();
    if (isRead == false) {
        error->report(tr("Duplicates by Number: ") + found->errorText());
        delete found;
        return;
    }
    duplicates = found;
    showGroups();
}

QString DialogDuplicatesByNumber::stateText(DuplicatesByNumber::State state) const
{
    if (state == DuplicatesByNumber::Kept) {
        return "+";
    }
    if (state == DuplicatesByNumber::Deleted) {
        return "-";
    }
    return tr("keep");
}

// Copies, size and the hashes come first
int DialogDuplicatesByNumber::statusColumn() const
{
    return 2 + duplicates->hashNames().size();
}

void DialogDuplicatesByNumber::showGroups()
{
    QStringList labels;
    labels << tr("Duplicates") << tr("Size") << duplicates->hashNames() << tr("Status") << tr("File");
    ui->treeGroups->setColumnCount(labels.size());
    ui->treeGroups->setHeaderLabels(labels);
    ui->treeGroups->header()->setSectionResizeMode(QHeaderView::ResizeToContents);

    int column = statusColumn();
    QList<QTreeWidgetItem *> items;
    for (int group = 0; group < duplicates->groupCount(); group++) {
        QList<int> groupFiles = duplicates->filesOf(group);
        QStringList texts;
        texts << numberText(groupFiles.size());
        texts << QLocale().formattedDataSize(duplicates->groupSize(group));
        for (const QByteArray &hash : duplicates->groupHashes(group)) {
            texts << QString::fromLatin1(hash);
        }
        QTreeWidgetItem *top = new QTreeWidgetItem(texts);
        top->setData(0, Qt::UserRole, group);
        for (int file : groupFiles) {
            QTreeWidgetItem *row = new QTreeWidgetItem();
            row->setData(0, Qt::UserRole, file);
            row->setText(column, stateText(duplicates->state(file)));
            row->setText(column + 1, duplicates->fileText(file));
            row->setToolTip(column + 1, duplicates->fileText(file));
            top->addChild(row);
        }
        items << top;
    }
    ui->treeGroups->addTopLevelItems(items);
    ui->treeGroups->expandAll();
    if (items.isEmpty() == false) {
        ui->treeGroups->setCurrentItem(items.first()->child(0));
    }
    // Enter in the list must not start a new search, the decisions would be lost
    ui->pushButtonSearch->setDefault(false);
    ui->buttonBox->button(QDialogButtonBox::Save)->setEnabled(true);
    showButtons();
    showSummary();
}

int DialogDuplicatesByNumber::currentFile() const
{
    QTreeWidgetItem *item = ui->treeGroups->currentItem();
    if ((duplicates == nullptr) or (item == nullptr) or (item->parent() == nullptr)) {
        return -1;
    }
    if (item->parent()->isHidden() == true) {
        return -1;
    }
    return item->data(0, Qt::UserRole).toInt();
}

QTreeWidgetItem *DialogDuplicatesByNumber::rowOf(int file) const
{
    QTreeWidgetItem *top = ui->treeGroups->topLevelItem(duplicates->groupOf(file));
    for (int i = 0; i < top->childCount(); i++) {
        if (top->child(i)->data(0, Qt::UserRole).toInt() == file) {
            return top->child(i);
        }
    }
    return nullptr;
}

void DialogDuplicatesByNumber::showChange(int file)
{
    int group = duplicates->groupOf(file);
    QTreeWidgetItem *top = ui->treeGroups->topLevelItem(group);
    int column = statusColumn();
    for (int i = 0; i < top->childCount(); i++) {
        QTreeWidgetItem *row = top->child(i);
        row->setText(column, stateText(duplicates->state(row->data(0, Qt::UserRole).toInt())));
    }

    bool isDone = duplicates->isDone(group);
    top->setHidden(isDone);
    if (isDone == false) {
        ui->treeGroups->setCurrentItem(rowOf(file));
    } else {
        // The next group that is still open, else the one before
        QTreeWidgetItem *next = nullptr;
        for (int other = group + 1; (other < ui->treeGroups->topLevelItemCount()) and (next == nullptr); other++) {
            if (ui->treeGroups->topLevelItem(other)->isHidden() == false) {
                next = ui->treeGroups->topLevelItem(other)->child(0);
            }
        }
        for (int other = group - 1; (other >= 0) and (next == nullptr); other--) {
            if (ui->treeGroups->topLevelItem(other)->isHidden() == false) {
                next = ui->treeGroups->topLevelItem(other)->child(0);
            }
        }
        ui->treeGroups->setCurrentItem(next);
    }
    ui->treeGroups->setFocus();
    showButtons();
    showSummary();
}

void DialogDuplicatesByNumber::on_pushButtonKeepOnly_clicked()
{
    int file = currentFile();
    if (file < 0) {
        return;
    }
    duplicates->keepOnly(file);
    showChange(file);
}

void DialogDuplicatesByNumber::on_pushButtonKeepThis_clicked()
{
    int file = currentFile();
    if (file < 0) {
        return;
    }
    duplicates->keep(file);
    showChange(file);
}

void DialogDuplicatesByNumber::on_pushButtonDeleteThis_clicked()
{
    int file = currentFile();
    if (file < 0) {
        return;
    }
    if (duplicates->remove(file) == false) {
        error->report(tr("Duplicates by Number: The last file of a group always stays."));
        return;
    }
    showChange(file);
}

void DialogDuplicatesByNumber::on_pushButtonUndo_clicked()
{
    if (duplicates == nullptr) {
        return;
    }
    int file = duplicates->undo();
    if (file < 0) {
        return;
    }
    showChange(file);
}

void DialogDuplicatesByNumber::on_treeGroups_currentItemChanged(QTreeWidgetItem *, QTreeWidgetItem *)
{
    showButtons();
}

void DialogDuplicatesByNumber::showButtons()
{
    int file = currentFile();
    bool isFile = (file >= 0);
    bool isKept = false;
    bool canDelete = false;
    if (isFile == true) {
        isKept = (duplicates->state(file) == DuplicatesByNumber::Kept);
        canDelete = duplicates->canDelete(file);
    }
    ui->pushButtonKeepOnly->setEnabled(isFile);
    ui->pushButtonKeepThis->setEnabled((isFile == true) and (isKept == false));
    ui->pushButtonDeleteThis->setEnabled(canDelete);
    ui->pushButtonUndo->setEnabled((duplicates != nullptr) and (duplicates->canUndo() == true));
}

void DialogDuplicatesByNumber::showSummary()
{
    DuplicatesByNumber::Summary summary = duplicates->summary();
    QString text = tr("No duplicates were found.");
    if (summary.groups > 0) {
        text = tr("%Ln groups of duplicates, %1 of them still open.", nullptr, summary.groups)
               .arg(numberText(summary.openGroups));
        text.append(" " + tr("%1 of %Ln files are put on the list of files to delete (%2).", nullptr, summary.files)
                    .arg(numberText(summary.toDelete), QLocale().formattedDataSize(summary.sizeToDelete)));
    }
    ui->labelSummary->setText(text);
}

void DialogDuplicatesByNumber::on_buttonBox_accepted()
{
    QString keepFile = ui->lineEditKeepFile->text();
    QString deleteFile = ui->lineEditDeleteFile->text();
    if ((duplicates == nullptr) or (keepFile.isEmpty() == true) or (deleteFile.isEmpty() == true)) {
        error->reportEmptyField();
        return;
    }
    if (isSameTarget(keepFile, deleteFile) == true) {
        error->report(tr("Duplicates by Number: Both lists have the same file name."));
        return;
    }
    if ((mayOverwrite(ui->lineEditKeepFile, this) == false) or (mayOverwrite(ui->lineEditDeleteFile, this) == false)) {
        return;
    }
    if (duplicates->save(keepFile, deleteFile) == false) {
        error->report(tr("Duplicates by Number: ") + duplicates->errorText());
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", deleteFile);
    error->checkForErrors();
    emit openResults(keepFile);
    emit openResults(deleteFile);
    accept();
}

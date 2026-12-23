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

#include "dialogduplicatedirs.h"
#include "ui_dialogduplicatedirs.h"
#include "dialoghelper.h"
#include "dialogpathconflicts.h"
#include "dialogreferencedirs.h"

#include <QDir>
#include <QLocale>
#include <QProgressDialog>

static const int maxDifferences = 5000;

static QString numberText(qint64 number)
{
    return QLocale().toString(number);
}

static int dirNumberOf(QTreeWidgetItem *item)
{
    return item->data(0, Qt::UserRole).toInt();
}

DialogDuplicateDirs::DialogDuplicateDirs(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogDuplicateDirs)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    this->setWindowFlags(this->windowFlags() | Qt::WindowMaximizeButtonHint);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
    dirs = nullptr;

    ui->buttonBox->button(QDialogButtonBox::Save)->setText(tr("Save Both Lists"));
    ui->buttonBox->button(QDialogButtonBox::Close)->setText(tr("Close"));
    for (QTreeWidget *tree : {ui->treeDirs, ui->treeDifferences}) {
        tree->header()->setStretchLastSection(false);
        tree->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
        tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    }
    ui->splitter->setStretchFactor(0, 2);
    ui->splitter->setStretchFactor(1, 1);
    clearResult();
}

DialogDuplicateDirs::~DialogDuplicateDirs()
{
    delete dirs;
    delete ui;
}

// Called by the button, the Esc key and the close button of the window
void DialogDuplicateDirs::reject()
{
    bool hasDecisions = (dirs != nullptr) and (dirs->hasChoices() == true);
    if ((hasDecisions == true) and (mayDiscardDecisions(this) == false)) {
        return;
    }
    QDialog::reject();
}

void DialogDuplicateDirs::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogDuplicateDirs::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogDuplicateDirs::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogDuplicateDirs::on_pushButtonKeepFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditKeepFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogDuplicateDirs::on_pushButtonDeleteFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditDeleteFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

// The result of another list must not be saved by mistake
void DialogDuplicateDirs::on_lineEditLoadFile_textChanged(const QString &text)
{
    showHashes(ui->comboHash, QStringList() << text);
    clearResult();
    conflicts = PathConflicts();
}

void DialogDuplicateDirs::clearResult()
{
    delete dirs;
    dirs = nullptr;
    ui->treeDirs->clear();
    ui->treeDifferences->clear();
    ui->labelSummary->clear();
    ui->pushButtonKeep->setEnabled(false);
    ui->pushButtonReference->setEnabled(false);
    ui->buttonBox->button(QDialogButtonBox::Save)->setEnabled(false);
}

void DialogDuplicateDirs::on_pushButtonSearch_clicked()
{
    if (ui->lineEditLoadFile->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }

    QString hashToUse = ui->comboHash->currentData().toString();

    DuplicateDirs *found = new DuplicateDirs();
    if (dirs != nullptr) {
        found->takeChoicesFrom(*dirs);
    }
    bool isRead = found->open(ui->lineEditLoadFile->text(), hashToUse);
    if (isRead == true) {
        if (DialogPathConflicts::solve(conflicts, QStringList() << ui->lineEditLoadFile->text(), QStringList(), this) == false) {
            delete found;
            return;
        }
        QApplication::setOverrideCursor(Qt::WaitCursor);
        isRead = found->read(conflicts);
        if (isRead == true) {
            found->search(ui->checkOnlyTop->isChecked(), ui->spinPercent->value());
        }
        QApplication::restoreOverrideCursor();
    }
    clearResult();
    if (isRead == false) {
        error->report(tr("Find Duplicate Directories: ") + found->errorText());
        delete found;
        return;
    }

    dirs = found;
    QList<int> groups;
    for (int group = 0; group < dirs->groupCount(); group++) {
        groups << group;
    }
    compareGroups(groups);

    QList<QTreeWidgetItem *> items;
    for (int group : groups) {
        QTreeWidgetItem *top = new QTreeWidgetItem();
        fillGroup(top, group);
        items << top;
    }
    ui->treeDirs->blockSignals(true);
    ui->treeDirs->addTopLevelItems(items);
    ui->treeDirs->expandAll();
    ui->treeDirs->blockSignals(false);
    ui->pushButtonReference->setEnabled(groups.isEmpty() == false);
    ui->buttonBox->button(QDialogButtonBox::Save)->setEnabled(true);
    showSummary();
}

void DialogDuplicateDirs::compareGroups(QList<int> groups)
{
    // The dates of changed files are read from the disk, this can take some time
    QProgressDialog progress(tr("Comparing the directories..."), tr("Continue without Dates"), 0, groups.size(), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(1000);
    dirs->setReadDates(true);
    for (int i = 0; i < groups.size(); i++) {
        progress.setValue(i);
        if (progress.wasCanceled() == true) {
            dirs->setReadDates(false);
        }
        dirs->compareGroup(groups.at(i));
    }
    progress.setValue(groups.size());
}

void DialogDuplicateDirs::fillGroup(QTreeWidgetItem *top, int group)
{
    qDeleteAll(top->takeChildren());

    int kept = dirs->keptDir(group);
    QFont bold = top->font(0);
    bold.setBold(true);
    top->setData(0, Qt::UserRole, kept);
    top->setFont(0, bold);
    top->setText(0, tr("Keep: %1").arg(dirs->dirText(kept)));
    top->setToolTip(0, dirs->dirText(kept));
    top->setText(1, numberText(dirs->comparison(kept).files));
    top->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);

    for (int number : dirs->otherDirs(group)) {
        const DuplicateDirs::Comparison &comparison = dirs->comparison(number);
        QString newer = numberText(comparison.newer);
        QString older = numberText(comparison.older);
        if ((comparison.changed > 0) and (comparison.withoutDate == comparison.changed)) {
            newer = "?";
            older = "?";
        }
        QStringList texts;
        texts << dirs->dirText(number);
        texts << numberText(comparison.files) << numberText(comparison.duplicates);
        texts << numberText(comparison.missing) << numberText(comparison.added);
        texts << numberText(comparison.changed) << numberText(comparison.larger) << numberText(comparison.smaller);
        texts << newer << older;

        QTreeWidgetItem *item = new QTreeWidgetItem(texts);
        item->setData(0, Qt::UserRole, number);
        item->setToolTip(0, texts.first());
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(0, Qt::Unchecked);
        if (dirs->isDeletedFrom(number) == true) {
            item->setCheckState(0, Qt::Checked);
        }
        for (int column = 1; column < texts.size(); column++) {
            item->setTextAlignment(column, Qt::AlignRight | Qt::AlignVCenter);
        }
        top->addChild(item);
    }
}

// Shows groups again after another directory was chosen
void DialogDuplicateDirs::showGroups(QList<int> groups)
{
    compareGroups(groups);
    ui->treeDirs->blockSignals(true);
    for (int group : groups) {
        fillGroup(ui->treeDirs->topLevelItem(group), group);
        ui->treeDirs->topLevelItem(group)->setExpanded(true);
    }
    ui->treeDirs->blockSignals(false);
    on_treeDirs_currentItemChanged(ui->treeDirs->currentItem(), nullptr);
    showSummary();
}

void DialogDuplicateDirs::on_pushButtonKeep_clicked()
{
    QTreeWidgetItem *item = ui->treeDirs->currentItem();
    if ((item == nullptr) or (item->parent() == nullptr)) {
        return;
    }
    QTreeWidgetItem *top = item->parent();
    int group = ui->treeDirs->indexOfTopLevelItem(top);
    dirs->keepDir(group, dirNumberOf(item));
    ui->treeDirs->setCurrentItem(top);
    showGroups(QList<int>() << group);
}

void DialogDuplicateDirs::on_pushButtonReference_clicked()
{
    DialogReferenceDirs reference(dirs, this);
    if (reference.exec() != QDialog::Accepted) {
        return;
    }
    QList<int> changedGroups;
    for (int group = 0; group < dirs->groupCount(); group++) {
        int number = reference.newChoice(group);
        if (number != dirs->keptDir(group)) {
            dirs->keepDir(group, number);
            changedGroups << group;
        }
    }
    dirs->setReferences(reference.references());
    showGroups(changedGroups);
}

void DialogDuplicateDirs::on_treeDirs_currentItemChanged(QTreeWidgetItem *current, QTreeWidgetItem *)
{
    bool isOther = (current != nullptr) and (current->parent() != nullptr);
    ui->pushButtonKeep->setEnabled(isOther);
    showDifferences(current);
}

void DialogDuplicateDirs::on_treeDirs_itemChanged(QTreeWidgetItem *item, int column)
{
    if ((column == 0) and (item->parent() != nullptr)) {
        dirs->setDeleteFrom(dirNumberOf(item), item->checkState(0) == Qt::Checked);
        showSummary();
    }
}

void DialogDuplicateDirs::showDifferences(QTreeWidgetItem *item)
{
    ui->treeDifferences->clear();
    if ((item == nullptr) or (item->parent() == nullptr)) {
        return;
    }
    int group = ui->treeDirs->indexOfTopLevelItem(item->parent());
    int number = dirNumberOf(item);
    QList<DuplicateDirs::Difference> differences = dirs->differences(group, number);
    QList<QTreeWidgetItem *> rows;
    QTreeWidgetItem *duplicates = duplicateGroup(group, number);
    if (duplicates != nullptr) {
        rows << duplicates;
    }
    for (int i = 0; (i < differences.size()) and (i < maxDifferences); i++) {
        rows << differenceRow(differences.at(i), number, dirs->keptDir(group));
    }
    if (differences.size() > maxDifferences) {
        QStringList texts;
        texts << tr("... and %1 more").arg(numberText(differences.size() - maxDifferences));
        rows << new QTreeWidgetItem(texts);
    }
    ui->treeDifferences->addTopLevelItems(rows);
}

// The duplicates stay together in one group. It is closed at first, because it can be long.
QTreeWidgetItem *DialogDuplicateDirs::duplicateGroup(int group, int number)
{
    QList<int> duplicates = dirs->duplicateFiles(group, number);
    if (duplicates.isEmpty() == true) {
        return nullptr;
    }
    QStringList title;
    title << tr("Duplicates: %1").arg(numberText(duplicates.size()));
    QTreeWidgetItem *top = new QTreeWidgetItem(title);
    QFont bold = top->font(0);
    bold.setBold(true);
    top->setFont(0, bold);
    for (int i = 0; (i < duplicates.size()) and (i < maxDifferences); i++) {
        int file = duplicates.at(i);
        QStringList texts;
        texts << dirs->fileText(number, file) << tr("duplicate") << numberText(dirs->fileSize(file));
        QTreeWidgetItem *row = new QTreeWidgetItem(texts);
        row->setToolTip(0, texts.first());
        row->setTextAlignment(2, Qt::AlignRight | Qt::AlignVCenter);
        top->addChild(row);
    }
    if (duplicates.size() > maxDifferences) {
        QStringList texts;
        texts << tr("... and %1 more").arg(numberText(duplicates.size() - maxDifferences));
        top->addChild(new QTreeWidgetItem(texts));
    }
    return top;
}

QTreeWidgetItem *DialogDuplicateDirs::differenceRow(const DuplicateDirs::Difference &difference, int number, int kept)
{
    QStringList texts;
    if (difference.file < 0) {
        texts << dirs->fileText(kept, difference.keptFile) << tr("missing");
        texts << "" << numberText(dirs->fileSize(difference.keptFile)) << "" << "";
    } else if (difference.keptFile < 0) {
        texts << dirs->fileText(number, difference.file) << tr("new");
        texts << numberText(dirs->fileSize(difference.file)) << "" << "" << "";
    } else {
        qint64 size = dirs->fileSize(difference.file);
        qint64 keptSize = dirs->fileSize(difference.keptFile);
        QString sizeWord = tr("same size");
        if (size > keptSize) {
            sizeWord = tr("larger");
        } else if (size < keptSize) {
            sizeWord = tr("smaller");
        }
        QDateTime time = dirs->changeTime(difference.file);
        QDateTime keptTime = dirs->changeTime(difference.keptFile);
        QString timeWord = tr("date unknown");
        if ((time.isValid() == true) and (keptTime.isValid() == true)) {
            timeWord = tr("same date");
            if (DuplicateDirs::isNewer(time, keptTime) == true) {
                timeWord = tr("newer");
            } else if (DuplicateDirs::isNewer(keptTime, time) == true) {
                timeWord = tr("older");
            }
        }
        texts << dirs->fileText(number, difference.file) << tr("changed: %1, %2").arg(sizeWord, timeWord);
        texts << numberText(size) << numberText(keptSize);
        texts << QLocale().toString(time, QLocale::ShortFormat) << QLocale().toString(keptTime, QLocale::ShortFormat);
    }
    QTreeWidgetItem *row = new QTreeWidgetItem(texts);
    row->setToolTip(0, texts.first());
    row->setTextAlignment(2, Qt::AlignRight | Qt::AlignVCenter);
    row->setTextAlignment(3, Qt::AlignRight | Qt::AlignVCenter);
    return row;
}

void DialogDuplicateDirs::showSummary()
{
    DuplicateDirs::Summary summary = dirs->summary();
    QString text = tr("No duplicate directories were found.");
    if (dirs->groupCount() > 0) {
        text = tr("%Ln groups of directories.", nullptr, dirs->groupCount());
        text.append(" " + tr("%1 of %Ln files are put on the list of files to delete (%2).", nullptr, summary.files)
                    .arg(numberText(summary.toDelete), QLocale().formattedDataSize(summary.sizeToDelete)));
    }
    if (summary.otherDuplicates > 0) {
        text.append(" " + tr("%Ln other duplicates stay.", nullptr, summary.otherDuplicates));
    }
    ui->labelSummary->setText(text);
}

void DialogDuplicateDirs::on_buttonBox_accepted()
{
    QString keepFile = ui->lineEditKeepFile->text();
    QString deleteFile = ui->lineEditDeleteFile->text();
    if ((dirs == nullptr) or (keepFile.isEmpty() == true) or (deleteFile.isEmpty() == true)) {
        error->reportEmptyField();
        return;
    }
    if (isSameTarget(keepFile, deleteFile) == true) {
        error->report(tr("Find Duplicate Directories: Both lists have the same file name."));
        return;
    }
    if ((mayOverwrite(ui->lineEditKeepFile, this) == false) or (mayOverwrite(ui->lineEditDeleteFile, this) == false)) {
        return;
    }
    if (dirs->save(keepFile, deleteFile) == false) {
        error->report(tr("Find Duplicate Directories: ") + dirs->errorText());
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", deleteFile);
    error->checkForErrors();
    emit openResults(keepFile);
    emit openResults(deleteFile);
    accept();
}

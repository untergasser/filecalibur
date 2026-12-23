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

#include "dialogfilemanager.h"
#include "ui_dialogfilemanager.h"
#include "dialoghelper.h"

#include <QFontMetrics>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLocale>
#include <QPushButton>

static QString sizeText(qint64 size)
{
    return QLocale().formattedDataSize(size);
}

static QString coloredText(int color, QString text)
{
    return "<span style=\"color:" + FileManagerLook::color(color).name() + "\">" + text.toHtmlEscaped() + "</span>";
}

DialogFileManager::DialogFileManager(FileManager *found, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogFileManager)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    this->setWindowFlags(this->windowFlags() | Qt::WindowMaximizeButtonHint);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
    error = nullptr;
    manager = found;
    listModel = new FileManagerListModel(manager, this);
    treeModel = new FileManagerTreeModel(manager, this);

    ui->buttonBox->button(QDialogButtonBox::Save)->setText(tr("Save Lists"));
    ui->buttonBox->button(QDialogButtonBox::Close)->setText(tr("Close"));
    // Enter in the list must neither save nor close the window
    const QList<QAbstractButton *> buttons = ui->buttonBox->buttons();
    for (QAbstractButton *button : buttons) {
        QPushButton *pushButton = qobject_cast<QPushButton *>(button);
        if (pushButton != nullptr) {
            pushButton->setAutoDefault(false);
            pushButton->setDefault(false);
        }
    }
    ui->labelColors->setText(colorsText());
    ui->pushButtonUndo->setShortcut(QKeySequence::Undo);

    ui->tableFiles->setModel(listModel);
    ui->tableFiles->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableFiles->setSelectionMode(QAbstractItemView::ExtendedSelection);
    ui->tableFiles->setWordWrap(false);
    // As low as the rows of the tree, to see more files at once
    ui->tableFiles->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    ui->tableFiles->verticalHeader()->setDefaultSectionSize(ui->tableFiles->fontMetrics().height() + 6);
    // The file name is the last column, because its length varies
    ui->tableFiles->horizontalHeader()->setStretchLastSection(true);
    ui->tableFiles->resizeColumnsToContents();

    ui->treeFiles->setModel(treeModel);
    ui->treeFiles->setTreePosition(FileManagerTreeModel::NameColumn);
    ui->treeFiles->setUniformRowHeights(true);
    ui->treeFiles->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->treeFiles->setSelectionMode(QAbstractItemView::ExtendedSelection);
    ui->treeFiles->setAllColumnsShowFocus(true);
    ui->treeFiles->header()->setStretchLastSection(false);
    ui->treeFiles->header()->setSectionResizeMode(FileManagerTreeModel::NameColumn, QHeaderView::Stretch);
    openTopFolders();
    ui->treeFiles->resizeColumnToContents(FileManagerTreeModel::SizeColumn);
    setButtonWidths();

    ui->tableFiles->installEventFilter(this);
    ui->treeFiles->installEventFilter(this);
    showView();
    showChange();
}

DialogFileManager::~DialogFileManager()
{
    // The views must not ask the models after the manager is gone
    ui->tableFiles->setModel(nullptr);
    ui->treeFiles->setModel(nullptr);
    delete listModel;
    delete treeModel;
    delete manager;
    delete ui;
}

// Called by the button, the Esc key and the close button of the window
void DialogFileManager::reject()
{
    if ((manager->canUndo() == true) and (mayDiscardDecisions(this) == false)) {
        return;
    }
    QDialog::reject();
}

void DialogFileManager::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

QString DialogFileManager::colorsText() const
{
    QStringList parts;
    parts << coloredText(FileManager::Green, tr("dark green: kept"));
    parts << coloredText(FileManager::Blue, tr("blue: kept (another duplicate is kept as well)"));
    parts << coloredText(FileManager::Grey, tr("gray: on the list to delete (a duplicate is kept)"));
    parts << coloredText(FileManager::Red, tr("red: on the list to delete (no duplicate is kept)"));
    return parts.join(", ") + ". " + tr("Point at a file to see its duplicates.").toHtmlEscaped();
}

// The columns in front get the width of their text, also if the first files have no copies
void DialogFileManager::setButtonWidths()
{
    const int margin = 12;
    QFont bold = font();
    bold.setBold(true);
    QFontMetrics metrics(bold);
    int signWidth = metrics.horizontalAdvance("+") + 2 * margin;
    QString keepText = FileManagerLook::buttonData(KeepColumn, FileManager::Plus, true, Qt::DisplayRole).toString();
    int keepWidth = metrics.horizontalAdvance(keepText) + 2 * margin;
    ui->tableFiles->setColumnWidth(PlusColumn, signWidth);
    ui->tableFiles->setColumnWidth(MinusColumn, signWidth);
    ui->tableFiles->setColumnWidth(KeepColumn, keepWidth);
    ui->treeFiles->setColumnWidth(PlusColumn, signWidth);
    ui->treeFiles->setColumnWidth(MinusColumn, signWidth);
    ui->treeFiles->setColumnWidth(KeepColumn, keepWidth);
}

// The top folders are open, and below them each folder that is the only content of its folder
void DialogFileManager::openTopFolders()
{
    for (int row = 0; row < treeModel->rowCount(); row++) {
        QModelIndex index = treeModel->index(row, 0);
        int folder = treeModel->folderOf(index);
        while (folder >= 0) {
            ui->treeFiles->expand(index);
            bool isOnlyFolder = (manager->subfolders(folder).size() == 1) and (manager->filesIn(folder).isEmpty() == true);
            if (isOnlyFolder == false) {
                break;
            }
            index = treeModel->index(0, 0, index);
            folder = treeModel->folderOf(index);
        }
    }
}

bool DialogFileManager::isTreeShown() const
{
    return ui->stackedWidget->currentWidget() == ui->pageTree;
}

void DialogFileManager::on_radioInFiles_toggled(bool checked)
{
    if (checked == true) {
        showView();
    }
}

void DialogFileManager::on_radioByPath_toggled(bool checked)
{
    if (checked == true) {
        showView();
    }
}

void DialogFileManager::on_radioBySize_toggled(bool checked)
{
    if (checked == true) {
        showView();
    }
}

void DialogFileManager::on_radioTree_toggled(bool checked)
{
    if (checked == true) {
        showView();
    }
}

void DialogFileManager::showView()
{
    int file = currentFile();
    if (ui->radioTree->isChecked() == true) {
        ui->stackedWidget->setCurrentWidget(ui->pageTree);
    } else {
        FileManager::Order kind = FileManager::InFiles;
        if (ui->radioByPath->isChecked() == true) {
            kind = FileManager::ByPath;
        } else if (ui->radioBySize->isChecked() == true) {
            kind = FileManager::BySize;
        }
        listModel->setOrder(kind);
        ui->stackedWidget->setCurrentWidget(ui->pageList);
    }
    if (file >= 0) {
        showFile(file);
    }
}

int DialogFileManager::currentFile() const
{
    if (isTreeShown() == false) {
        QModelIndex index = ui->tableFiles->currentIndex();
        if (index.isValid() == false) {
            return -1;
        }
        return listModel->fileAt(index.row());
    }
    QModelIndex index = ui->treeFiles->currentIndex();
    int file = treeModel->fileOf(index);
    if (file >= 0) {
        return file;
    }
    int folder = treeModel->folderOf(index);
    if (folder < 0) {
        return -1;
    }
    // The first file as the tree shows it, the folders come first
    while (manager->subfolders(folder).isEmpty() == false) {
        folder = manager->subfolders(folder).first();
    }
    if (manager->filesIn(folder).isEmpty() == true) {
        return -1;
    }
    return manager->filesIn(folder).first();
}

void DialogFileManager::showFile(int file)
{
    if (isTreeShown() == true) {
        QModelIndex index = treeModel->indexOfFile(file, FileManagerTreeModel::NameColumn);
        // Opens the folders above
        ui->treeFiles->scrollTo(index);
        ui->treeFiles->setCurrentIndex(index);
    } else {
        QModelIndex index = listModel->index(listModel->rowOf(file), PlusColumn);
        ui->tableFiles->setCurrentIndex(index);
        ui->tableFiles->scrollTo(index);
    }
}

QList<int> DialogFileManager::selectedFiles() const
{
    QList<int> chosen;
    if (isTreeShown() == false) {
        const QModelIndexList rows = ui->tableFiles->selectionModel()->selectedRows();
        for (const QModelIndex &index : rows) {
            chosen << listModel->fileAt(index.row());
        }
        return chosen;
    }
    const QModelIndexList rows = ui->treeFiles->selectionModel()->selectedRows();
    for (const QModelIndex &index : rows) {
        int file = treeModel->fileOf(index);
        int folder = treeModel->folderOf(index);
        if (file >= 0) {
            chosen << file;
        } else if (folder >= 0) {
            chosen += manager->filesBelow(folder);
        }
    }
    return chosen;
}

void DialogFileManager::on_tableFiles_clicked(const QModelIndex &index)
{
    if (index.isValid() == false) {
        return;
    }
    int file = listModel->fileAt(index.row());
    change(index.column(), QList<int>() << file, manager->hasCopies(file));
}

void DialogFileManager::on_treeFiles_clicked(const QModelIndex &index)
{
    QList<int> chosen;
    bool hasCopies = false;
    int file = treeModel->fileOf(index);
    int folder = treeModel->folderOf(index);
    if (file >= 0) {
        chosen << file;
        hasCopies = manager->hasCopies(file);
    } else if (folder >= 0) {
        chosen = manager->filesBelow(folder);
        hasCopies = manager->hasCopiesBelow(folder);
    }
    change(index.column(), chosen, hasCopies);
}

void DialogFileManager::change(int column, const QList<int> &chosen, bool hasCopies)
{
    if (chosen.isEmpty() == true) {
        return;
    }
    if (column == PlusColumn) {
        manager->setState(chosen, FileManager::Plus);
    } else if (column == MinusColumn) {
        manager->setState(chosen, FileManager::Minus);
    } else if ((column == KeepColumn) and (hasCopies == true)) {
        manager->keepAndDeleteCopies(chosen);
    } else {
        return;
    }
    showChange();
}

bool DialogFileManager::eventFilter(QObject *watched, QEvent *event)
{
    bool isView = (watched == ui->tableFiles) or (watched == ui->treeFiles);
    if ((isView == true) and (event->type() == QEvent::KeyPress)) {
        QKeyEvent *key = static_cast<QKeyEvent *>(event);
        if ((key->key() == Qt::Key_Plus) or (key->key() == Qt::Key_Minus)) {
            FileManager::State wanted = FileManager::Plus;
            if (key->key() == Qt::Key_Minus) {
                wanted = FileManager::Minus;
            }
            manager->setState(selectedFiles(), wanted);
            showChange();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void DialogFileManager::on_pushButtonUndo_clicked()
{
    QList<int> changed = manager->undo();
    if (changed.isEmpty() == true) {
        return;
    }
    showChange();
    showFile(changed.first());
}

// The models ask the manager, so the views only have to be drawn again
void DialogFileManager::showChange()
{
    ui->tableFiles->viewport()->update();
    ui->treeFiles->viewport()->update();
    ui->pushButtonUndo->setEnabled(manager->canUndo());
    showSummary();
}

void DialogFileManager::showSummary()
{
    FileManager::Summary counts = manager->summary();
    QString text = tr("Plus list: %Ln files (%1).", nullptr, counts.plusFiles).arg(sizeText(counts.plusSize));
    text += " " + tr("Minus list: %Ln files (%1).", nullptr, counts.minusFiles).arg(sizeText(counts.minusSize));
    if (counts.blueFiles > 0) {
        text += " " + tr("%Ln kept files have another kept duplicate.", nullptr, counts.blueFiles);
    }
    if (counts.redFiles > 0) {
        text += " " + tr("%Ln files to delete have no duplicate that is kept (%1).", nullptr, counts.redFiles)
                .arg(sizeText(counts.redSize));
    }
    ui->labelSummary->setText(text);
}

void DialogFileManager::on_pushButtonPlusFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditPlusFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogFileManager::on_pushButtonMinusFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditMinusFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogFileManager::on_buttonBox_accepted()
{
    FileManager::Summary counts = manager->summary();
    bool writePlus = (counts.plusFiles > 0);
    bool writeMinus = (counts.minusFiles > 0);
    QString plusFile = ui->lineEditPlusFile->text();
    QString minusFile = ui->lineEditMinusFile->text();
    bool isPlusMissing = (writePlus == true) and (plusFile.isEmpty() == true);
    bool isMinusMissing = (writeMinus == true) and (minusFile.isEmpty() == true);
    if ((isPlusMissing == true) or (isMinusMissing == true)) {
        error->reportEmptyField();
        return;
    }
    if ((writePlus == true) and (writeMinus == true) and (isSameTarget(plusFile, minusFile) == true)) {
        error->report(tr("File Manager: Both lists have the same file name."));
        return;
    }
    if ((writePlus == true) and (mayOverwrite(ui->lineEditPlusFile, this) == false)) {
        return;
    }
    if ((writeMinus == true) and (mayOverwrite(ui->lineEditMinusFile, this) == false)) {
        return;
    }
    if (manager->save(plusFile, minusFile) == false) {
        error->report(tr("File Manager: ") + manager->errorText());
        return;
    }
    // An empty list is not written, an older file with its name stays as it is
    if ((writePlus == false) and (plusFile.isEmpty() == false)) {
        error->newErr(tr("File Manager: The plus list is empty, it was not saved: ") + plusFile);
    }
    if ((writeMinus == false) and (minusFile.isEmpty() == false)) {
        error->newErr(tr("File Manager: The minus list is empty, it was not saved: ") + minusFile);
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    if (writeMinus == true) {
        settings.setValue("dataPlace", minusFile);
    } else {
        settings.setValue("dataPlace", plusFile);
    }
    error->checkForErrors();
    if (writePlus == true) {
        emit openResults(plusFile);
    }
    if (writeMinus == true) {
        emit openResults(minusFile);
    }
    accept();
}

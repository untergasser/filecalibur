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

#include "dialogfilemanagerstart.h"
#include "ui_dialogfilemanagerstart.h"
#include "dialogfilemanager.h"
#include "dialoghelper.h"
#include "dialogpathconflicts.h"
#include "filemanager.h"

DialogFileManagerStart::DialogFileManagerStart(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogFileManagerStart)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
}

DialogFileManagerStart::~DialogFileManagerStart()
{
    delete ui;
}

void DialogFileManagerStart::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogFileManagerStart::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogFileManagerStart::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogFileManagerStart::on_pushButtonLoadFile_2_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile_2, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogFileManagerStart::on_lineEditLoadFile_textChanged(const QString &)
{
    showHashes(ui->comboHash, QStringList() << ui->lineEditLoadFile->text() << ui->lineEditLoadFile_2->text());
}

void DialogFileManagerStart::on_lineEditLoadFile_2_textChanged(const QString &)
{
    showHashes(ui->comboHash, QStringList() << ui->lineEditLoadFile->text() << ui->lineEditLoadFile_2->text());
}

void DialogFileManagerStart::on_buttonBox_accepted()
{
    QString firstName = ui->lineEditLoadFile->text();
    QString secondName = ui->lineEditLoadFile_2->text();
    if (firstName.isEmpty() == true) {
        error->reportEmptyField();
        return;
    }
    if ((secondName.isEmpty() == false) and (isSameFile(firstName, secondName) == true)) {
        error->report(tr("File Manager: Both lists are the same file."));
        return;
    }

    FileManager::State firstState = FileManager::Plus;
    QString firstList = tr("Plus list");
    QString secondList = tr("Minus list");
    if (ui->radioMinus->isChecked() == true) {
        firstState = FileManager::Minus;
        firstList = tr("Minus list");
        secondList = tr("Plus list");
    }
    QStringList fileNames;
    QStringList listNames;
    fileNames << firstName;
    listNames << firstList;
    if (secondName.isEmpty() == false) {
        fileNames << secondName;
        listNames << secondList;
    }

    // With different contents for the same path the user decides which entry is valid
    PathConflicts conflicts;
    if (DialogPathConflicts::solve(conflicts, fileNames, listNames, this->parentWidget()) == false) {
        return;
    }
    FileManager *manager = new FileManager();
    QApplication::setOverrideCursor(Qt::WaitCursor);
    bool isRead = manager->read(firstName, firstState, secondName, ui->comboHash->currentData().toString(), conflicts);
    QApplication::restoreOverrideCursor();
    if (isRead == false) {
        error->report(tr("File Manager: ") + manager->errorText());
        delete manager;
        return;
    }
    if (manager->fileCount() == 0) {
        error->report(tr("File Manager: The lists contain no files."));
        delete manager;
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", firstName);

    DialogFileManager *window = new DialogFileManager(manager, this->parentWidget());
    window->setErrDB(error);
    window->show();
}

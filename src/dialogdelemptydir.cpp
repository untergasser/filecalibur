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

#include "dialogdelemptydir.h"
#include "ui_dialogdelemptydir.h"
#include "dialoghelper.h"

DialogDelEmptyDir::DialogDelEmptyDir(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogDelEmptyDir)
{
    ui->setupUi(this);
}

DialogDelEmptyDir::~DialogDelEmptyDir()
{
    delete ui;
}

void DialogDelEmptyDir::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogDelEmptyDir::on_pushButtonDir_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditPath, QFileDialog::getExistingDirectory
                    (this, tr("Select Directory"),
                     settings.value("workPlace").toString(), QFileDialog::ShowDirsOnly));
}

void DialogDelEmptyDir::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogDelEmptyDir::on_buttonBox_accepted()
{
    if (ui->lineEditPath->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }

    QString folder = ui->lineEditPath->text();
    QString logName = ui->lineEditSaveFile->text();
    bool saveLog = (logName.isEmpty() == false);

    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("workPlace", folder);

    if ((QDir::isAbsolutePath(folder) == false) or (QDir(folder).exists() == false)) {
        error->report(tr("Delete Empty Directories: The directory must exist and be given as a full path: ") + folder);
        return;
    }

    // The simulation shows its result only in the log file
    if ((ui->checkBoxSimulate->isChecked() == true) and (saveLog == false)) {
        error->report(tr("Delete Empty Directories: A simulation needs a log file."));
        return;
    }

    QFile log(logName);
    if (saveLog == true) {
        if (log.open(QIODevice::WriteOnly | QIODevice::Text) == false) {
            error->report(tr("Delete Empty Directories: Nothing was deleted, error opening log file: ") + logName);
            return;
        }
        settings.setValue("dataPlace", logName);
    }

    // Now we walk through the directories
    traverseDirs(folder, true);

    if (saveLog == true) {
        QString strOut = logData.join("\n");
        log.write(strOut.toUtf8());
        if (log.flush() == false) {
            error->newErr(tr("Delete Empty Directories: Error writing log file: ") + logName);
        }
        log.close();
    }
    error->checkForErrors();
}

// Returns true if the directory was deleted, in a simulation if it would be deleted
bool DialogDelEmptyDir::traverseDirs(QString dirCurr, bool isChosenDir)
{
    if (QFileInfo(dirCurr).isReadable() == false) {
        error->newErr(tr("Delete Empty Directories: The directory cannot be read: ") + dirCurr);
        return false;
    }

    QDir current(dirCurr);
    current.setSorting(QDir::Name);
    current.setFilter(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);

    // First take care of the subdirectories. Links lead out of the chosen directory
    // and hidden directories belong to programs, both count as content. With the
    // option empty files do not count, they are removed with their directory.
    bool withEmptyFiles = ui->checkBoxEmptyFiles->isChecked();
    bool isEmpty = true;
    QStringList emptyFiles;
    QFileInfoList content = current.entryInfoList();
    for (int i = 0; i < content.size(); ++i) {
        QFileInfo fileInfo = content.at(i);
        bool isLink = (fileInfo.isSymLink() == true) or (fileInfo.isJunction() == true);
        bool isEmptyFile = (fileInfo.isFile() == true) and (isLink == false) and (fileInfo.size() == 0);
        if ((withEmptyFiles == true) and (isEmptyFile == true)) {
            emptyFiles << fileInfo.absoluteFilePath();
            continue;
        }
        if ((fileInfo.isDir() == false) or (isLink == true) or (fileInfo.isHidden() == true)) {
            isEmpty = false;
            continue;
        }
        if (traverseDirs(fileInfo.absoluteFilePath(), false) == false) {
            isEmpty = false;
        }
    }

    // Then take care of the directory itself
    if ((isEmpty == false) or (isChosenDir == true)) {
        return false;
    }
    if (ui->checkBoxSimulate->isChecked() == true) {
        for (const QString &file : emptyFiles) {
            logData << tr("Would Move to Trash - ") + file;
        }
        logData << tr("Would Delete - ") + dirCurr;
        return true;
    }
    for (const QString &file : emptyFiles) {
        QString problem = moveEmptyFile(file);
        if (problem.isEmpty() == false) {
            logData << tr("Not Deleted - ") + file;
            error->newErr(problem);
            return false;
        }
        logData << tr("Moved to Trash - ") + file;
    }
    // Only works on empty directories
    if (current.rmdir(dirCurr) == false) {
        logData << tr("Not Deleted - ") + dirCurr;
        error->newErr(tr("Delete Empty Directories: Error deleting directory: ") + dirCurr);
        return false;
    }
    logData << tr("Deleted - ") + dirCurr;
    return true;
}

// The file is checked again, it could have got a content in the meantime. Without
// a trash for this drive the file stays, it is never deleted instead.
QString DialogDelEmptyDir::moveEmptyFile(QString path)
{
    QFileInfo info(path);
    bool isLink = (info.isSymLink() == true) or (info.isJunction() == true);
    if ((info.isFile() == false) or (isLink == true) or (info.size() != 0)) {
        return tr("Delete Empty Directories: Not removed, the file is not empty anymore: ") + path;
    }
    QFile file(path);
    if (file.moveToTrash() == false) {
        return tr("Delete Empty Directories: Not removed, the file could not be moved to the trash: ") + path + " (" + file.errorString() + ")";
    }
    if (QFileInfo::exists(path) == true) {
        return tr("Delete Empty Directories: Not removed, the file could not be moved to the trash: ") + path;
    }
    return "";
}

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

#include "dialogdeletefiles.h"
#include "ui_dialogdeletefiles.h"
#include "dialoghelper.h"

#include "collection.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QProgressDialog>

static QString withSlash(QString path)
{
    if (path.endsWith("/") == false) {
        path.append("/");
    }
    return path;
}

static QString comparable(QString path)
{
    // On a Mac the same umlaut can be stored in two ways
    path = path.normalized(QString::NormalizationForm_C);
#ifdef Q_OS_WIN
    path = path.toLower();
#endif
    return path;
}

// For the folder "foo" this is false for "foobar", for "foo/.." and for everything behind a link in "foo".
// A file behind a link can be somewhere else, or be the only copy of a file that is listed without the link.
static bool isInFolder(QString fileName, QString folder)
{
    QString cleanFolder = withSlash(QDir::cleanPath(folder));
    QString cleanFile = QDir::cleanPath(fileName);
    if (cleanFile.startsWith(cleanFolder) == false) {
        return false;
    }

    QString realPlace = QFileInfo(fileName).dir().canonicalPath();
    if (realPlace.isEmpty() == true) {
        // The place does not exist, deleting will report it
        return true;
    }
    QString realFolder = QDir(folder).canonicalPath();
    if (realFolder.isEmpty() == true) {
        return false;
    }
    QString wayToFile = QFileInfo(cleanFile.mid(cleanFolder.size())).path();
    QString expectedPlace = QDir::cleanPath(withSlash(realFolder) + wayToFile);
    return comparable(realPlace) == comparable(expectedPlace);
}

DialogDeleteFiles::DialogDeleteFiles(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogDeleteFiles)
{
    ui->setupUi(this);
}

DialogDeleteFiles::~DialogDeleteFiles()
{
    delete ui;
}

void DialogDeleteFiles::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogDeleteFiles::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogDeleteFiles::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogDeleteFiles::on_pushButtonDir_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditPath, QFileDialog::getExistingDirectory
                    (this, tr("Select Directory"),
                     settings.value("workPlace").toString(), QFileDialog::ShowDirsOnly));
}

void DialogDeleteFiles::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogDeleteFiles::on_buttonBox_accepted()
{
    if (ui->lineEditLoadFile->text().isEmpty() || ui->lineEditPath->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }

    QString listName = ui->lineEditLoadFile->text();
    QString folder = ui->lineEditPath->text();
    QString logName = ui->lineEditSaveFile->text();
    bool saveLog = (logName.isEmpty() == false);

    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("workPlace", folder);

    // Nothing is deleted before the whole list was read without an error
    CollectionReader input;
    input.open(listName);
    QList<ListedFile> files;
    while (input.readLine() == true) {
        if (input.isComment() == true) {
            continue;
        }
        ListedFile listed;
        listed.path = collectionText(input.path());
        listed.size = input.fileSize();
        files << listed;
    }
    if (input.errorText().isEmpty() == false) {
        error->report(tr("Delete Files: ") + input.errorText());
        return;
    }
    if (QDir::isAbsolutePath(folder) == false) {
        error->report(tr("Delete Files: The directory must be given as a full path: ") + folder);
        return;
    }

    QFile log(logName);
    if (saveLog == true) {
        if (isSameFile(logName, listName) == true) {
            error->report(tr("Delete Files: The log file and the list are the same file."));
            return;
        }
        if (log.open(QIODevice::WriteOnly | QIODevice::Text) == false) {
            error->report(tr("Delete Files: Nothing was deleted, error opening log file: ") + logName);
            return;
        }
        settings.setValue("dataPlace", logName);
    }

    // Moving to the trash takes some time for every file
    QProgressDialog progress(tr("Deleting the files..."), tr("Stop"), 0, files.size(), this->parentWidget());
    progress.setWindowModality(Qt::ApplicationModal);
    progress.setMinimumDuration(1000);
    progress.setValue(0);
    QElapsedTimer sinceUpdate;
    sinceUpdate.start();

    for (int i = 0; i < files.size(); ++i) {
        if (sinceUpdate.elapsed() > 100) {
            progress.setValue(i);
            sinceUpdate.restart();
        }
        if (progress.wasCanceled() == true) {
            int notDeleted = static_cast<int>(files.size() - i);
            error->newErr(tr("Delete Files: Stopped, %n files of the list were not deleted.", nullptr, notDeleted));
            break;
        }

        const ListedFile &listed = files.at(i);
        QString problem = whyNotDelete(listed, folder);
        QString logLine = tr("Deleted - ");
        if (ui->radioTrash->isChecked() == true) {
            logLine = tr("Moved to Trash - ");
        }
        bool isAllowed = problem.isEmpty();
        if (isAllowed == true) {
            if (ui->radioTrash->isChecked() == true) {
                problem = moveToTrash(listed.path);
            } else {
                QFile fileToDel(listed.path);
                if (fileToDel.remove() == false) {
                    problem = tr("Delete Files: Error deleting file: ") + listed.path + " (" + fileToDel.errorString() + ")";
                }
            }
        }
        if (problem.isEmpty() == false) {
            error->newErr(problem);
            // Windows deletes files that are too large for the trash
            if ((isAllowed == true) and (QFileInfo::exists(listed.path) == false)) {
                logLine = tr("Deleted - ");
            } else {
                logLine = tr("Not Deleted - ");
            }
        }
        if (saveLog == true) {
            logLine.append(listed.path + "\n");
            log.write(logLine.toUtf8());
            if (log.flush() == false) {
                error->newErr(tr("Delete Files: Stopped, error writing log file: ") + logName);
                break;
            }
        }
    }
    progress.setValue(files.size());
    error->checkForErrors();
}

// Without a trash for this drive the file stays, it is never deleted instead
QString DialogDeleteFiles::moveToTrash(QString path)
{
    QFile file(path);
    if (file.moveToTrash() == false) {
        return tr("Delete Files: Not deleted, the file could not be moved to the trash: ") + path + " (" + file.errorString() + ")";
    }
    if (QFileInfo::exists(path) == true) {
        return tr("Delete Files: Not deleted, the file could not be moved to the trash: ") + path;
    }
    if (file.fileName().isEmpty() == true) {
        // Windows does this with files that are too large for the trash
        return tr("Delete Files: The file was deleted, but it is not in the trash: ") + path;
    }
    return "";
}

// Returns an empty text if the file is in the folder and has the size from the list
QString DialogDeleteFiles::whyNotDelete(const ListedFile &listed, QString folder)
{
    if (isInFolder(listed.path, folder) == false) {
        return tr("Delete Files: Not deleted, the file is outside the authorized directory or behind a link: ") + listed.path;
    }

    QFileInfo info(listed.path);
    if ((info.exists() == false) and (info.isSymLink() == false)) {
        // Deleting will report it
        return "";
    }
    if (info.size() != listed.size) {
        return tr("Delete Files: Not deleted, the file size differs from the list: ") + listed.path;
    }
    return "";
}

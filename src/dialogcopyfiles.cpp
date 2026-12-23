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

#include "dialogcopyfiles.h"
#include "ui_dialogcopyfiles.h"
#include "dialoghelper.h"

#include "collection.h"
#include "filecopier.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QMessageBox>
#include <QSet>
#include <QStorageInfo>

// Also empty files take some time
static const qint64 workPerFile = 10000;

DialogCopyFiles::DialogCopyFiles(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogCopyFiles)
{
    ui->setupUi(this);
}

DialogCopyFiles::~DialogCopyFiles()
{
    delete ui;
}

void DialogCopyFiles::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogCopyFiles::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogCopyFiles::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogCopyFiles::on_pushButtonDir_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditPath, QFileDialog::getExistingDirectory
                    (this, tr("Select Directory"),
                     settings.value("copyPlace").toString(), QFileDialog::ShowDirsOnly));
}

void DialogCopyFiles::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogCopyFiles::on_buttonBox_accepted()
{
    if (ui->lineEditLoadFile->text().isEmpty() || ui->lineEditPath->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }

    QString listName = ui->lineEditLoadFile->text();
    QString folder = ui->lineEditPath->text();
    QString logName = ui->lineEditSaveFile->text();

    // Nothing is copied before the whole list was read without an error
    QList<ListedFile> files;
    if (readList(listName, files) == false) {
        return;
    }
    if ((QDir::isAbsolutePath(folder) == false) or (QDir(folder).exists() == false)) {
        error->report(tr("Copy Files: The directory must exist and be given as a full path: ") + folder);
        return;
    }
    if ((logName.isEmpty() == false) and (isSameFile(logName, listName) == true)) {
        error->report(tr("Copy Files: The log file and the list are the same file."));
        return;
    }
    if (mayOverwrite(ui->lineEditSaveFile, this->parentWidget()) == false) {
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("copyPlace", folder);
    if (folder.endsWith("/") == false) {
        folder.append("/");
    }

    Preview preview;
    if (look(files, folder, preview) == false) {
        return;
    }
    // If no file can be copied, the result says why
    if ((preview.files > 0) and (isConfirmed(preview, folder) == false)) {
        return;
    }
    copyFiles(files, folder, logName);
}

bool DialogCopyFiles::readList(QString listName, QList<ListedFile> &files)
{
    CollectionReader input;
    input.open(listName);
    QSet<QByteArray> known;
    bool hasFullPaths = false;
    while (input.readLine() == true) {
        if (input.isComment() == true) {
            continue;
        }
        if (isFullPath(input.path()) == true) {
            hasFullPaths = true;
        }
        // The same file listed twice is copied only once
        QByteArray entry = QByteArray::number(input.fileSize()) + "," + comparablePath(input.path());
        if (known.contains(entry) == true) {
            continue;
        }
        known.insert(entry);
        ListedFile listed;
        listed.path = collectionText(input.path());
        listed.size = input.fileSize();
        files << listed;
    }
    if (input.errorText().isEmpty() == false) {
        error->report(tr("Copy Files: ") + input.errorText());
        return false;
    }
    if ((files.isEmpty() == false) and (hasFullPaths == false)) {
        error->report(tr("Copy Files: The list has only relative paths. Add the full paths with Modify Path first."));
        return false;
    }
    return true;
}

bool DialogCopyFiles::look(const QList<ListedFile> &files, QString folder, Preview &preview)
{
    WorkProgress progress(tr("Checking the files..."), tr("Stop"), files.size(), this->parentWidget());
    TargetNames names(folder);
    for (const ListedFile &listed : files) {
        progress.add(1);
        if (progress.isStopped() == true) {
            return false;
        }
        if (QFileInfo(listed.path).isShortcut() == true) {
            preview.shortcuts++;
            continue;
        }
        if (FileCopier::whyNotCopy(listed.path, listed.size).isEmpty() == false) {
            preview.notPossible++;
            continue;
        }
        if (names.isInDirectory(listed.path) == true) {
            preview.sameFiles++;
            continue;
        }
        preview.files++;
        preview.size += listed.size;
        QString name = QFileInfo(listed.path).fileName();
        QString freeName = names.freeName(name);
        if (freeName != name) {
            preview.takenNames++;
        }
        // The content is only compared while copying, it takes as long as copying itself
        if (names.withSize(name, listed.size).isEmpty() == true) {
            preview.neededSpace += listed.size;
            names.use(name, freeName, listed.size);
        }
    }
    preview.inDirectory = static_cast<int>(QDir(folder).entryList(QDir::Files | QDir::Hidden | QDir::System).size());
    return true;
}

QString DialogCopyFiles::sameFilesText(int sameFiles)
{
    return tr("%Ln files of the list are in the selected directory themselves and stay as they are. If you delete the files of the list later, they are deleted as well.",
              nullptr, sameFiles);
}

// Shows what will be copied, nothing happens before the user agrees
bool DialogCopyFiles::isConfirmed(const Preview &preview, QString folder)
{
    QLocale locale;
    qint64 freeSpace = QStorageInfo(folder).bytesAvailable();
    if ((freeSpace >= 0) and (freeSpace < preview.neededSpace)) {
        error->report(tr("Copy Files: Nothing was copied. The files need %1, but only %2 are free on the drive.")
                      .arg(locale.formattedDataSize(preview.neededSpace), locale.formattedDataSize(freeSpace)));
        return false;
    }

    QString text = tr("%Ln files (%1) will be copied to this directory:", nullptr, preview.files)
                   .arg(locale.formattedDataSize(preview.size));
    text.append("\n" + folder);
    text.append("\n\n" + tr("%Ln files are there already.", nullptr, preview.inDirectory));
    if (freeSpace >= 0) {
        text.append(" " + tr("Free space on the drive: %1").arg(locale.formattedDataSize(freeSpace)));
    }
    if (preview.takenNames > 0) {
        text.append("\n" + tr("%Ln new files have a name that is taken. They get a number, or are left out if the content is the same as well.",
                              nullptr, preview.takenNames));
    }
    if (preview.sameFiles > 0) {
        text.append("\n" + sameFilesText(preview.sameFiles));
    }
    if (preview.notPossible > 0) {
        text.append("\n" + tr("%Ln files of the list cannot be copied because they are missing or have changed.",
                              nullptr, preview.notPossible));
    }
    if (preview.shortcuts > 0) {
        text.append("\n" + tr("%Ln shortcuts (.lnk) of the list cannot be copied.", nullptr, preview.shortcuts));
    }
    text.append("\n\n" + tr("Continue?"));
    QMessageBox::StandardButton answer = QMessageBox::question(this->parentWidget(), tr("Copy Files from List"), text,
                                                               QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    return answer == QMessageBox::Yes;
}

void DialogCopyFiles::copyFiles(const QList<ListedFile> &files, QString folder, QString logName)
{
    QFile log(logName);
    bool saveLog = (logName.isEmpty() == false);
    if (saveLog == true) {
        if (log.open(QIODevice::WriteOnly | QIODevice::Text) == false) {
            error->report(tr("Copy Files: Nothing was copied, error opening log file: ") + logName);
            return;
        }
        QSettings settings("A. Untergasser", "Filecalibur");
        settings.setValue("dataPlace", logName);
    }

    qint64 allWork = 0;
    for (const ListedFile &listed : files) {
        allWork += listed.size + workPerFile;
    }
    WorkProgress progress(tr("Copying the files..."), tr("Stop"), allWork, this->parentWidget());
    FileCopier copier(folder, &progress);

    int copied = 0;
    int numbered = 0;
    int alreadyThere = 0;
    int sameFiles = 0;
    int notCopied = 0;
    qint64 doneWork = 0;
    bool isEnded = false;
    QStringList problems;
    for (int i = 0; (i < files.size()) and (isEnded == false); ++i) {
        const ListedFile &listed = files.at(i);
        int left = static_cast<int>(files.size() - i);
        if (progress.isStopped() == true) {
            problems << tr("Copy Files: Stopped, %n files of the list were not copied.", nullptr, left);
            break;
        }

        // The file can have changed since the question
        QString problem = FileCopier::whyNotCopy(listed.path, listed.size);
        FileCopier::Result result = FileCopier::NotCopied;
        if (problem.isEmpty() == true) {
            result = copier.copy(listed.path, listed.size);
            problem = copier.errorText();
        }

        QString logLine = tr("Not Copied - ") + listed.path;
        if (result == FileCopier::StoppedByUser) {
            problems << tr("Copy Files: Stopped, %n files of the list were not copied.", nullptr, left);
            break;
        }
        if (result == FileCopier::Copied) {
            copied++;
            if (copier.targetName() != QFileInfo(listed.path).fileName()) {
                numbered++;
            }
            logLine = tr("Copied - ") + listed.path + " -> " + copier.targetName();
        } else if (result == FileCopier::AlreadyThere) {
            alreadyThere++;
            logLine = tr("Already There - ") + listed.path + " = " + copier.targetName();
        } else if (result == FileCopier::SameFile) {
            sameFiles++;
            logLine = tr("Same File - ") + listed.path;
        } else {
            notCopied++;
            problems << problem;
        }
        if (result == FileCopier::TargetFailed) {
            isEnded = true;
            if (left > 1) {
                problems << tr("Copy Files: Because of this, %n more files of the list were not copied.", nullptr, left - 1);
            }
        }
        if (saveLog == true) {
            logLine.append("\n");
            log.write(logLine.toUtf8());
            if (log.flush() == false) {
                problems << tr("Copy Files: Stopped, error writing log file: ") + logName;
                isEnded = true;
            }
        }
        doneWork += listed.size + workPerFile;
        progress.setDone(doneWork);
    }

    progress.finish();

    // First the result, then what went wrong
    QStringList text;
    text << tr("%Ln files were copied.", nullptr, copied);
    if (numbered > 0) {
        text << tr("%Ln of them got a number because the name was taken.", nullptr, numbered);
    }
    if (alreadyThere > 0) {
        text << tr("%Ln files were there already with the same name and content.", nullptr, alreadyThere);
    }
    if (sameFiles > 0) {
        text << sameFilesText(sameFiles);
    }
    if (notCopied > 0) {
        text << tr("%Ln files were not copied.", nullptr, notCopied);
    }
    error->newErr(tr("Copy Files: ") + text.join(" "));
    for (const QString &problem : problems) {
        error->newErr(problem);
    }
    error->checkForErrors();
}

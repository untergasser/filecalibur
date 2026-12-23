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

#ifndef DIALOGCOPYFILES_H
#define DIALOGCOPYFILES_H

#include <QDialog>
#include <QFileDialog>
#include <QSettings>

#include "dialogerrormessage.h"

namespace Ui {
class DialogCopyFiles;
}

// Copies the files of a list into one directory, without their subdirectories
class DialogCopyFiles : public QDialog
{
    Q_OBJECT
    
public:
    explicit DialogCopyFiles(QWidget *parent = 0);
    ~DialogCopyFiles();
    
    void setLoadFile(QString suggestion);
    void setErrDB(DialogErrorMessage *err);

private slots:
    void on_pushButtonLoadFile_clicked();
    void on_pushButtonDir_clicked();
    void on_pushButtonSaveFile_clicked();
    void on_buttonBox_accepted();

private:
    struct ListedFile {
        QString path;
        qint64 size;
    };

    // What will happen, for the question before the start
    struct Preview {
        int files = 0;
        qint64 size = 0;
        // Without the files that are probably there already
        qint64 neededSpace = 0;
        int takenNames = 0;
        // They are in the directory themselves and are not copied
        int sameFiles = 0;
        int notPossible = 0;
        int shortcuts = 0;
        int inDirectory = 0;
    };

    bool readList(QString listName, QList<ListedFile> &files);
    // False if the user stopped it
    bool look(const QList<ListedFile> &files, QString folder, Preview &preview);
    bool isConfirmed(const Preview &preview, QString folder);
    // Without this warning the user could think that they exist twice and delete the files of the list
    QString sameFilesText(int sameFiles);
    void copyFiles(const QList<ListedFile> &files, QString folder, QString logName);

    DialogErrorMessage *error;

    Ui::DialogCopyFiles *ui;
};

#endif // DIALOGCOPYFILES_H

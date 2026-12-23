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

#ifndef DIALOGFILEMANAGER_H
#define DIALOGFILEMANAGER_H

#include <QDialog>
#include <QFileDialog>
#include <QModelIndex>
#include <QSettings>

#include "dialogerrormessage.h"
#include "filemanager.h"
#include "filemanagermodels.h"

namespace Ui {
class DialogFileManager;
}

// Shows the files of FileManager as a list or as a tree. A click on + or - in front of a file
// or folder changes it, both views show the same state. At the end both lists are saved.
class DialogFileManager : public QDialog
{
    Q_OBJECT

public:
    // Takes over the manager
    explicit DialogFileManager(FileManager *found, QWidget *parent = 0);
    ~DialogFileManager();

    void setErrDB(DialogErrorMessage *err);
    void reject();

signals:
    void openResults(QString res);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void on_radioInFiles_toggled(bool checked);
    void on_radioByPath_toggled(bool checked);
    void on_radioBySize_toggled(bool checked);
    void on_radioTree_toggled(bool checked);
    void on_tableFiles_clicked(const QModelIndex &index);
    void on_treeFiles_clicked(const QModelIndex &index);
    void on_pushButtonUndo_clicked();
    void on_pushButtonPlusFile_clicked();
    void on_pushButtonMinusFile_clicked();
    void on_buttonBox_accepted();

private:
    bool isTreeShown() const;
    // Keeps the current file when the view changes
    void showView();
    // -1 if there is none, for a folder its first file
    int currentFile() const;
    void showFile(int file);
    // The files of the selected rows, of a folder all files below
    QList<int> selectedFiles() const;
    // A click in one of the columns in front
    void change(int column, const QList<int> &chosen, bool hasCopies);
    void showChange();
    void showSummary();
    QString colorsText() const;
    void setButtonWidths();
    void openTopFolders();

    DialogErrorMessage *error;
    FileManager *manager;
    FileManagerListModel *listModel;
    FileManagerTreeModel *treeModel;

    Ui::DialogFileManager *ui;
};

#endif // DIALOGFILEMANAGER_H

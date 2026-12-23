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

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QCloseEvent>
#include <QMainWindow>
#include <QSettings>

#include "dialogabout.h"
#include "dialogmanual.h"
#include "dialogoptions.h"
#include "dialogerrormessage.h"
#include "dialogcalchash.h"
#include "dialogrunhashdeep.h"
#include "dialogmodifypath.h"
#include "dialogextractpath.h"
#include "dialogremovepath.h"
#include "dialogremovefiles.h"
#include "dialogaddfiles.h"
#include "dialogjoinfiles.h"
#include "dialogpositivehashing.h"
#include "dialognegativehashing.h"
#include "dialogcompletehashing.h"
#include "dialogfindduplicates.h"
#include "dialogduplicatedirs.h"
#include "dialogfindlongname.h"
#include "dialogfindfiles.h"
#include "dialogduplicatesbynumber.h"
#include "dialogfilemanagerstart.h"
#include "dialogdifftool.h"
#include "dialogrsync.h"
#include "dialogcopyfiles.h"
#include "dialogdeletefiles.h"
#include "dialogdelemptydir.h"
#include "filedatamodel.h"

#include <QProcess>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTableWidget>
#include <QFileDialog>
#include <QSettings>
#include <QUrl>
#include <QDesktopServices>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT
    
public slots:
    void runHashes(QString program, QStringList hashes, QStringList arguments, QString saFi);
    void killHashDeep();
    void hashDeepUpdateError();
    void hashDeepUpdateList();
    void hashDeepFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void hashDeepError(QProcess::ProcessError err);
    void updateTable(QString fileSt);

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

private slots:
    void on_actionCalculate_Hashes_triggered();

    void updateTable();
    void readFileToMem();
    void readFileToMem(QString fileSt);
    void setFile(QString file_String);

    void on_actionOpen_triggered();
    void on_actionSync_Directories_triggered();
    void on_actionModify_Path_triggered();
    void on_actionRemove_Path_triggered();
    void on_actionExtract_Path_triggered();
    void on_actionRemove_Files_triggered();
    void on_actionAdd_Files_triggered();
    void on_actionJoin_Files_triggered();
    void on_actionPositive_Hashing_triggered();
    void on_actionNegative_Hashing_triggered();
    void on_actionComplete_Hashing_triggered();
    void on_actionSettings_triggered();
    void on_actionFind_Duplicates_triggered();
    void on_actionFind_Duplicate_Directories_triggered();
    void on_actionCompare_Files_triggered();
    void on_actionCopy_Files_from_List_triggered();
    void on_actionDelete_Files_from_List_triggered();
    void on_actionDelete_Empty_Directories_triggered();
    void on_actionSupport_triggered();
    void on_actionHashdeep_triggered();
    void on_actionRhash_triggered();
    void on_actionWinmerge_triggered();
    void on_actionTutorials_triggered();
    void on_actionClose_triggered();
    void on_actionExit_triggered();
    void on_actionAbout_triggered();
    void on_tableView_doubleClicked(const QModelIndex &index);
    void on_actionFilecalibur_on_GitHub_triggered();
    void on_actionManual_triggered();

    void on_actionFind_Long_Names_triggered();
    void on_actionFind_Files_triggered();
    void on_actionDuplicates_by_Number_triggered();
    void on_actionFile_Manager_triggered();

protected:
    void closeEvent(QCloseEvent *event);

private:
    QString finishHashList();

    Ui::MainWindow *ui;
    DialogOptions *options;
    DialogErrorMessage *error;
    DialogCalcHash *hashIt;
    DialogDiffTool *diffTool;
    DialogModifyPath *modifyPath;
    DialogRunHashDeep *hashRun;
    DialogRemovePath *removePath;
    DialogExtractPath *extractPath;
    DialogRemoveFiles *removeFiles;
    DialogAddFiles *addFiles;
    DialogJoinFiles *joinFiles;
    DialogPositiveHashing *positiveHashing;
    DialogNegativeHashing *negativeHashing;
    DialogCompleteHashing *completeHashing;
    DialogFindDuplicates *findDuplicates;
    DialogDuplicateDirs *duplicateDirs;
    DialogFindLongName *findLongName;
    DialogFindFiles *findFiles;
    DialogDuplicatesByNumber *duplicatesByNumber;
    DialogFileManagerStart *fileManagerStart;
    DialogCopyFiles *copyFiles;
    DialogDeleteFiles *deleteFiles;
    DialogDelEmptyDir *delEmptyDir;

    QString  hashdeep_saveFile;
    QString  hashdeep_resultFile;
    QFile hashdeep_partFile;
    QString hashdeep_folder;
    int hashdeep_trashFiles;
    bool hashdeep_killed;
    bool hashdeep_writeError;
    bool hashdeep_hasMessage;
    // "hashdeep" or "rhash"
    QString hashdeep_program;
    // Only while RHash is running
    QScopedPointer<QTemporaryDir> rhash_settings;

    QProcess hashdeep_bin;
    QByteArray hashdeep_data;

    QString table_line1;
    QString table_line2;
    QTableWidget *table;
    int table_cols;
    QStringList table_headers;
    QStringList table_content;
    FileDataModel table_model;
    bool table_used;
    QString programVersion;
};

#endif // MAINWINDOW_H

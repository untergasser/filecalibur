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

#include "dialogrunrsync.h"
#include "ui_dialogrunrsync.h"

DialogRunRsync::DialogRunRsync(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogRunRsync)
{
    ui->setupUi(this);
    rsync_running = false;
    rsync_killed = false;
    connect(&rsync_bin, SIGNAL(readyReadStandardOutput()), this, SLOT(rsyncUpdateText()));
    connect(&rsync_bin, SIGNAL(readyReadStandardError()), this, SLOT(rsyncUpdateError()));
    connect(&rsync_bin, SIGNAL(finished(int,QProcess::ExitStatus)), this, SLOT(rsyncFinished(int,QProcess::ExitStatus)));
    connect(&rsync_bin, SIGNAL(errorOccurred(QProcess::ProcessError)), this, SLOT(rsyncError(QProcess::ProcessError)));
    connect(ui->pushButton, SIGNAL(released()), this, SLOT(killRsync()));
}

DialogRunRsync::~DialogRunRsync()
{
    delete ui;
}

void DialogRunRsync::setCommand(QStringList com)
{
    command = com;
}

void DialogRunRsync::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogRunRsync::runRsync()
{
#ifdef Q_OS_WIN
    rsync_binPath = "robocopy";
#else
    rsync_binPath = "rsync";
#endif

    ui->plainTextEdit->appendPlainText("Command: ");
    ui->plainTextEdit->appendPlainText(rsync_binPath);
    ui->plainTextEdit->appendPlainText(" ");
    ui->plainTextEdit->appendPlainText(command.join(" "));

    rsync_running = true;
    rsync_bin.start(rsync_binPath, command);
    rsync_bin.closeWriteChannel();
}

void DialogRunRsync::reject()
{
    // Only the button ends a running sync, not closing the window
    if (rsync_running == false) {
        QDialog::reject();
    }
}

void DialogRunRsync::killRsync()
{
    if (rsync_running == true){
        rsync_killed = true;
        rsync_bin.kill();
    }
}

void DialogRunRsync::rsyncUpdateError()
{
    QByteArray newData = rsync_bin.readAllStandardError();
    ErrorMessage.append(QString::fromLocal8Bit(newData));
}

void DialogRunRsync::rsyncUpdateText()
{
    QByteArray newData = rsync_bin.readAllStandardOutput();
    ui->plainTextEdit->appendPlainText(QString::fromLocal8Bit(newData));

    // Rsync only mentions skipped links here, a line can arrive in two parts
    QByteArray skipped = "skipping non-regular file ";
    rsync_data.append(newData);
    QByteArrayList lines = rsync_data.split('\n');
    rsync_data = lines.takeLast();
    for (const QByteArray &line : lines) {
        if (line.startsWith(skipped) == true) {
            skippedLinks << QString::fromLocal8Bit(line.mid(skipped.size()));
        }
    }
}

void DialogRunRsync::rsyncFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
#ifdef Q_OS_WIN
    // Robocopy reports success with the codes below 8
    bool failed = (exitCode >= 8);
#else
    bool failed = (exitCode != 0);
#endif

    if (rsync_killed == true) {
        // Stopped by the user, this is no error
        ErrorMessage.clear();
        skippedLinks.clear();
    } else if (exitStatus == QProcess::CrashExit) {
        ErrorMessage.append(tr("%1 crashed").arg(rsync_binPath));
    } else if (failed == true) {
        ErrorMessage.append(tr("%1 ended with error code %2, the target may be incomplete.").arg(rsync_binPath).arg(exitCode));
    }
    rsync_running = false;
    ui->pushButton->setText("Close Window");
    showErrors();
}

void DialogRunRsync::rsyncError(QProcess::ProcessError err)
{
    if(err == QProcess::FailedToStart) {
        ErrorMessage.append(tr("%1 binary not found").arg(rsync_binPath));
        rsync_running = false;
        ui->pushButton->setText("Close Window");
        showErrors();
    }
}

void DialogRunRsync::showErrors()
{
    if (ErrorMessage.isEmpty() == false) {
        error->newErr(ErrorMessage);
        ErrorMessage.clear();
    }
    if (skippedLinks.isEmpty() == false) {
        QString names = skippedLinks.mid(0, 10).join("\n");
        if (skippedLinks.size() > 10) {
            names.append("\n...");
        }
        error->newErr(tr("Sync: %1 links or special files of the source were not copied:\n%2")
                      .arg(QString::number(skippedLinks.size()), names));
        skippedLinks.clear();
    }
    error->checkForErrors();
}

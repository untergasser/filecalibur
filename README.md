Filecalibur
-----------

Main Concept
------------
1. hashDeep or RHash reads a folder and writes a list of all 
   files with their size, hashes and path.
2. Filecalibur works only with these lists. It compares, 
   filters, joins and changes them and writes the result to a 
   new list. Your files are not touched.
3. Only the Dangerous Tools change real files: They copy or 
   delete the files of a list, remove empty folders and sync 
   folders.

In the end, files may be deleted based on these lists. So the 
most important rule is: No step may lose an entry or give a 
wrong result. If anything is unclear, Filecalibur stops with 
a message instead of guessing:

- A damaged or incomplete list is refused as a whole, and a 
  result is only saved if it is complete.
- Links are left out, so every file is listed only once.
- If a path is listed with different contents, you decide 
  which entry is valid.
- A file is only deleted if it is inside the chosen folder and 
  still has the size from the list.

The lists show the folders at the time of hashing. If files 
were changed, moved or deleted since then, make new lists 
before you delete anything.

Install on Windows
------------------
Filecalibur needs Windows 10 (version 1809) or newer.

The setup installs Filecalibur with hashDeep and RHash and 
offers to install WinMerge:  
https://github.com/untergasser/filecalibur/releases

To build Filecalibur yourself:

1. Install Git for Windows:  
   https://git-scm.com/download/win
2. Install Qt 6:  
   https://www.qt.io/download-open-source  
   The installer asks for a Qt account. Select Qt 6 with 
   "MinGW 64-bit", the matching MinGW compiler and Qt 
   Creator.
3. Open Git Bash and download the source code:  
   `git clone https://github.com/untergasser/filecalibur.git`
4. Open `filecalibur/src/Filecalibur.pro` in Qt Creator, 
   select the "MinGW 64-bit" kit and click Run.
5. Install WinMerge:  
   https://winmerge.org
6. Download hashDeep or RHash or both and unzip them:  
   https://github.com/jessek/hashdeep/releases/download/v4.4/md5deep-4.4.zip  
   https://sourceforge.net/projects/rhash/files/rhash/  
   hashDeep uses all processor cores; RHash knows more 
   hashes.

Filecalibur opens its settings at the first start; later you 
find them under File » Settings. Select `hashdeep64.exe`, 
`rhash.exe` and `WinMergeU.exe` there. Robocopy, which 
Filecalibur uses to sync folders, is part of Windows.

Install on Mac
--------------
Filecalibur needs macOS 14.4 or newer and runs on Intel and 
Apple Silicon.

1. Download `Filecalibur.dmg`, open it and copy Filecalibur 
   to the Applications folder:  
   https://github.com/untergasser/filecalibur/releases
2. Install hashDeep, RHash and Meld with Homebrew 
   (https://brew.sh):  
   `brew install hashdeep rhash`  
   `brew install --cask meld`  
   hashDeep uses all processor cores; RHash knows more 
   hashes. One of them is enough. Meld is for Compare Files.
3. Show the paths of these programs:  
   `which hashdeep rhash meld`
4. Start Filecalibur. macOS blocks the first start because 
   Apple has not checked the program. Open System Settings » 
   Privacy & Security, scroll down and click Open Anyway.
5. Filecalibur opens its settings at the first start. Enter 
   the paths from step 3 there. Later you find the settings 
   under Filecalibur » Settings.

Rsync, which Filecalibur uses to sync folders, is part of 
macOS.

To build Filecalibur yourself, follow the section "Mac" in 
`Howto_Release.md`.

Install on Linux
----------------
The commands are for Ubuntu 26.04; other distributions have 
similar packages. Filecalibur uses hashDeep or RHash to 
calculate the hashes and rsync to sync folders. hashDeep 
uses all processor cores; RHash knows more hashes. One of 
them is enough. Meld is for Compare Files: It shows two 
collections side by side and marks the differences, as 
WinMerge does on Windows.

```sh
sudo apt install git build-essential qt6-base-dev hashdeep rhash rsync meld
git clone https://github.com/untergasser/filecalibur.git
mkdir -p filecalibur/build-linux
cd filecalibur/build-linux
qmake6 ../src/Filecalibur.pro
make -j4
./Filecalibur
```

Filecalibur opens its settings at the first start. Enter 
`meld` there, without a path. `hashdeep` and `rhash` are 
already entered.

To start Filecalibur from any folder, copy it to the system: 
`sudo cp Filecalibur /usr/local/bin/`

Qt Creator is optional on Linux. It is the development 
environment of Qt and has a graphical editor for the dialogs. 
Install it with `sudo apt install qtcreator` and open 
`filecalibur/src/Filecalibur.pro`. It needs no Qt account.


Introduction
------------
Filecalibur is a tool that can serve many purposes, as long 
as files and folder structures are involved. The key to 
understanding Filecalibur's capabilities is to separate the 
concept of a file from its associated hash:

File
----
A file is a sequence of binary 0/1 numbers (bits) on a 
storage system. Usually the files are structured in folders 
for a better overview. Files can be as small as a few bytes 
(1 byte = 8 binary 0/1 numbers) or as large as several 
gigabytes (1 gigabyte = 1 000 000 000 bytes). We should 
assume that every single byte is important: If it is 
modified, the content of the file changes. In the worst 
case, the file is corrupt and its content is useless.

Hash
----
I keep things simple here, so let's think of a hash as a 
fingerprint of a file. Actually, it is the result of a 
mathematical function that sums up the entire file: a 
cryptic combination of numbers and letters. There are 
several hash functions, which return different results. For 
example, a hash of the function MD5 might look like 
d41d8cd98f00b204e9800998ecf8427e and a hash of the function 
SHA1 like da39a3ee5e6b4b0d3255bfef95601890afd80709.
  
Three things are essential here: 1) The hash of a certain 
function always has the same length, independent of the file 
size.  
2) Every single bit affects the hash. If one bit is changed, 
the hash will be totally different.  
3) The hash is unique for each file, but identical for files 
with the same content, independent of the file name.  
  
In extremely rare cases, different files can have the same 
hash, which is called a collision. For this application, 
collisions can be ignored.  
  
Filecalibur can calculate these hashes for all files in a 
folder, including all files in its subfolders. To be 
precise, Filecalibur only collects your input and runs an 
independent program, hashDeep or RHash, which calculates the 
hashes. The results are saved in a text file. I call this 
file a collection. In this collection, each line corresponds 
to one file. It contains the file size, the different hashes 
and the file name with its path. A nice feature is that this 
information does not depend on the software used to 
calculate it. A file will have the same size, hash and 
path/name information with any other software. Filecalibur 
can display and manipulate this information.  
At this point, we stop working with the real files and focus 
on the text file with their fingerprints, the hashes, 
instead. Files with the same content, called duplicates, can 
be identified by searching for identical hashes. Subfolders 
can be extracted or removed based on the path/name 
information. But the real power lies in comparing different 
collections by positive and negative hashing:

Positive Hashing
----------------
Collection A is checked hash by hash to see if the hash IS 
present in collection B. The file information is written to 
collection C only if the hash IS present. This function is 
useful to identify files that are identical in different 
collections.

Negative Hashing
----------------
Collection A is checked hash by hash to see if the hash is 
NOT present in collection B. The file information is written 
to collection C only if the hash is NOT present. This 
function is useful to identify files that exist only in 
collection A. Be aware that we only find files that are 
present in collection A but not in collection B. Files that 
are present in collection B but not in collection A are 
ignored. If these files are of interest, the collections 
have to be swapped.  
  
The power of Filecalibur lies in the unlimited possibilities 
to combine these operations and extract exactly what you 
want, even from very large collections.  
  
Finally, the Dangerous Tools allow you to manipulate your 
files. Filecalibur can use a collection to delete every 
single file in the collection from the storage system. At 
this point, the real files are looked up and removed from 
the storage system.

Important:
----------
I develop software in my spare time for fun and without any 
financial interest. This software is provided under the GNU 
General Public License (GPL) and might have bugs. There is 
no guarantee for anything - use it at your own risk! I have 
used this tool for years without any problems, but it may 
behave differently on other computers. Try it out on 
non-critical data first, and use it for anything important 
only if you are confident that it works as intended. If you 
find a bug, contact me with a description so that I can 
reproduce it.  
  
It also uses hashDeep, RHash, rsync (robocopy on Windows) 
and WinMerge (meld on Linux), which are provided under their 
own licenses.

Filecalibur uses Qt 6 under the GNU Lesser General Public 
License version 3 (LGPLv3). Source code of Qt:  
https://download.qt.io/archive/qt/6.12/6.12.1/single/qt-everywhere-src-6.12.1.tar.xz

Functions
---------
In this section, we walk through the essential functions of 
Filecalibur.

Create Hashes - Calculate Hashes
--------------------------------
Select Create Hashes » Calculate Hashes from the menu. In 
the dialog window, you have to provide the folder with the 
files to hash and the file where the collection will be 
saved. Filecalibur runs hashDeep or RHash to calculate the 
hashes and will display the collection once the program has 
finished. Be aware that each file has to be read completely 
to calculate the hash information. If terabytes of data are 
processed, this calculation may take several hours or days. 
In this case, it may be a good idea to run it overnight.  
The window shows which hashes are calculated. With 
"Change..." you can select others. Two collections can only 
be compared if they have a hash in common. hashDeep uses all 
processor cores, but it knows only MD5, SHA1, SHA256, TIGER 
and WHIRLPOOL. RHash also knows SHA512, SHA3, BLAKE3 and 
many more. "Fastest" uses hashDeep if it knows all selected 
hashes and the subfolders are included, and otherwise RHash. 
You can also select one of the programs.  
Links and files in the trash are left out of the collection, 
so that they do not count as duplicates.  
Sometimes the same folder can be reached in two ways, for 
example a network drive as `Z:\` and as `\\server\share`, or a 
drive that is mounted twice. Hash it only once. Otherwise 
every file counts as its own duplicate, and deleting this 
duplicate deletes the only file.

Collection - Modify Path
------------------------
Select Collection » Modify Path from the menu. In the dialog 
window, you have to provide the collection file, which is 
usually prefilled with the current file. Last, you have to 
provide the file where the new collection will be saved. The 
fields in between can be used to modify the path/name 
information by removing or adding something. Keep in mind 
that you work on the left part of the text, which 
corresponds to the top-level folders. This can be used to 
change the name of the root folder or to remove it to get 
relative paths. You can also change the drive letter.  
  
The field "Path shared by all files" shows the beginning 
that all paths of the list share. Copy it into "Text to 
REMOVE on the left side of the path" to get relative paths.  
  
Finally, the files can be sorted. This is useful because the 
files may be out of order, depending on the time required 
for hashing. Sorting in combination with switching the 
slashes brings the files into an order suitable for 
comparison. Folders come before files, numbers are sorted by 
their value, and upper and lower case do not matter: 
photo2.jpg comes before Photo10.jpg. This order is the same 
on every computer. Collections that were sorted with an 
older version of Filecalibur can have a different order. 
Sort them again before you compare them.

Collection - Remove Path
------------------------
Select Collection » Remove Path from the menu. In the dialog 
window, you have to provide the collection file, which is 
usually prefilled with the current file. Last, you have to 
provide the file where the new collection will be saved. In 
the field in the middle, you have to provide the path to 
remove. All entries in this folder are removed, and only the 
others are saved in the new collection. This is useful to 
remove a subfolder from a collection and keep the rest.

Collection - Extract Path
-------------------------
Select Collection » Extract Path from the menu. In the 
dialog window, you have to provide the collection file, 
which is usually prefilled with the current file. Last, you 
have to provide the file where the new collection will be 
saved. In the field in the middle, you have to provide the 
path to extract. All entries in this folder are saved in the 
new collection, and all others are discarded. This is useful 
to extract only one subfolder into a new collection.

Collection - Find Files
-----------------------
Select Collection » Find Files from the menu. In the dialog 
window, you have to provide the name of the file to find. 
Below it, you have to provide the collection file, which is 
usually prefilled with the current file. Last, you have to 
provide the file where the new collection will be saved. All 
entries with this file name are saved in the new collection, 
and all others are discarded. Only the name counts, not the 
folders in the path. Upper and lower case are ignored, 
unless you check "Match upper and lower case". With "Regular 
expression...", the name is a regular expression that has to 
describe the whole name: `.*\.jpg` finds all files whose 
name ends in .jpg. This is useful to find all versions of a 
file by its name, even if their content differs.

Collection - Remove Files
-------------------------
Select Collection » Remove Files from the menu. In the 
dialog window, you have to provide File A with the original 
list, which is usually prefilled with the current file. 
Second, you have to provide File B with the files to remove. 
Last, you have to provide the file where the new collection 
will be saved. All files of File A whose path is also in 
File B are removed, and only the others are saved in the new 
collection. The hashes are not compared, and nothing is 
deleted on the disk. This is useful to take the files you 
want to keep out of a list of duplicates before the rest is 
deleted (see Dangerous Tools - Delete Files from List). File 
B has to contain at least one file of each group of 
duplicates; otherwise, the whole group will be deleted.

Collection - Add Files
----------------------
Select Collection » Add Files from the menu. In the dialog 
window, you have to provide File A with the original list, 
which is usually prefilled with the current file. Second, 
you have to provide File B with the files to add. Last, you 
have to provide the file where the new collection will be 
saved. All files of File A and the files of File B whose 
path is not present in File A are saved in the new 
collection. In contrast to Join Files, a file of File B that 
is already in File A is not listed twice. This is useful to 
add a new folder to a collection without calculating all 
hashes again. If the size or the hash of a file differs 
between File A and File B, you decide which entry is valid 
(see Same Path, Different Contents).

Collection - Join Files
-----------------------
Select Collection » Join Files from the menu. In the dialog 
window, you have to provide the collection file, which is 
usually prefilled with the current file, and a second input 
file. Last, you have to provide the file where the new 
collection will be saved. Both files are joined and saved in 
the new collection. This is useful to add a folder to a 
collection.

Collection - Positive Hashing
-----------------------------
Select Collection » Positive Hashing from the menu. In the 
dialog window, you have to provide the test collection file 
(Test File), which is usually prefilled with the current 
file. Second, you have to provide the hash library 
collection (Hash File). Last, you have to provide the file 
where the new collection will be saved. The test collection 
is checked hash by hash to see if the hash IS present in the 
hash library collection. The file information is written to 
the new collection only if the hash IS present. This is 
useful to identify files that are identical in different 
collections. If files of the result have the same path in 
the hash library collection, Filecalibur warns you: They are 
the same files, not duplicates. All empty files have the 
same hash, but they do not count as duplicates. The option 
"Empty files" sets what happens to them. By default, they 
are left out of the result. With "Compare by path", an empty 
file is written only if the hash library collection has an 
empty file with the same path.

Collection - Negative Hashing
-----------------------------
Select Collection » Negative Hashing from the menu. In the 
dialog window, you have to provide the test collection file 
(Test File), which is usually prefilled with the current 
file. Second, you have to provide the hash library 
collection (Hash File). Last, you have to provide the file 
where the new collection will be saved. The test collection 
is checked hash by hash to see if the hash is NOT present in 
the hash library collection. The file information is written 
to the new collection only if the hash is NOT present. This 
is useful to identify unknown files in the test collection. 
Be aware that we only find files that are present in the 
test collection but not in the hash library collection. 
Files that are present in the hash library collection but 
not in the test collection are ignored. If these files are 
of interest, the collections have to be swapped. All empty 
files have the same hash, but they do not count as 
duplicates. The option "Empty files" sets what happens to 
them. By default, they are compared by path: an empty file 
is written only if the hash library collection has no empty 
file with the same path. With "Leave out of the result", 
they are never written.

Collection - Complete Hashing
-----------------------------
Select Collection » Complete Hashing from the menu. In the 
dialog window, you have to provide File A, which is usually 
prefilled with the current file, and File B. Both 
collections are compared only by their hashes, names and 
folders do not matter. At the end, you see how many files 
are in both collections, only in File A or only in File B. 
This is positive and negative hashing in both directions in 
one step.  
To keep the result, provide file names for the new 
collections. All four are optional: the files in both from 
File A, the files in both from File B, the files only in 
File A and the files only in File B. If you save files that 
are in both and some have the same path in File A and File 
B, Filecalibur warns you: They are the same files, not 
duplicates. All empty files have the same hash, so they are 
not compared, and only their number is shown.

Collection - Find Duplicates
----------------------------
Select Collection » Find Duplicates or Duplicates » Find 
Duplicates from the menu. In the dialog window, you have to 
provide the collection file, which is usually prefilled with 
the current file. Last, you have to provide the file where 
the new collection will be saved. The collection is checked 
hash by hash to see if a hash occurs more than once. The 
file information is written to the new collection only if 
the hash is present more than once. This is useful to 
identify duplicate files within a collection.  
You can choose whether all equal files are written, only the 
first one of equal files, or all except the first one. All 
except the first one is the list to delete the surplus 
duplicates (see Dangerous Tools - Delete Files from List). 
The first one is the one that comes first in the collection. 
As hashDeep writes the files in random order, "Sort the 
files by path first" is already checked. Here, the files of 
a folder come before those in its subfolders, and photo.jpg 
comes before photo (2).jpg. So the first one is most likely 
the original. Without this option, the order in the 
collection decides which file stays.  
Empty files are left out: they all have the same hash, but 
they do not count as duplicates.

Collection - Find Long Names
----------------------------
Select Collection » Find Long Names from the menu. In the 
dialog window, you have to provide the number of characters 
up to which names are ignored. Below it, you have to provide 
the collection file, which is usually prefilled with the 
current file. Last, you have to provide the file where the 
new collection will be saved. All entries whose file name is 
longer are saved in the new collection, and all others are 
discarded. With "Include path in character count", the whole 
path counts.

Collection - Compare Files
--------------------------
Select Collection » Compare Files from the menu. In the 
dialog window, you have to provide one collection file, 
which is usually prefilled with the current file, and a 
second collection file. Both files are compared with the 
tool WinMerge (meld on Linux). This is useful to identify 
tiny differences between collections.  
For best results, the path information should be identical. 
If you compare two folders on different drives, first use 
the Modify Path function to turn the absolute paths, which 
differ, into relative paths. Also sort the files to have the 
same order in both collections. Now the comparison is more 
informative.

Duplicates - Duplicates by Number
---------------------------------
Select Duplicates » Duplicates by Number from the menu. 
Provide the collection file, which is usually prefilled with 
the current file, and press Search. Files with the same 
content are shown in groups, the group with the most 
duplicates first. At the beginning all files are kept. 
Select a file and decide with a button:  
"+ (del rest)" keeps this file and puts the other files of 
the group on the list to delete, except those with a +. The 
group then disappears.  
"+" keeps this file in any case, even with "+ (del rest)".  
"-" puts only this file on the list to delete.  
A group also disappears when nothing is left to decide. The 
last file of a group always stays, and "Undo" takes back the 
last step. A path that is listed twice counts as one file. 
Empty files are left out: they all have the same hash and 
often serve a purpose, for example as a marker for a 
program.  
At the end, two collections are saved: the files to keep and 
the files to delete. Each file is in exactly one of them. To 
really delete the files, use the list of files to delete 
with Dangerous Tools - Delete Files from List.

Duplicates - Find Duplicate Directories
---------------------------------------
Select Duplicates » Find Duplicate Directories from the 
menu. This function finds folders that contain the same 
files. Provide the collection file, which is usually 
prefilled with the current file, and press Search. The 
folders are shown in groups. The first folder of each group 
is kept; at the beginning, this is the one with the most 
files. For each of the other folders you see how many files 
are duplicates, how many files of the kept folder are 
missing, how many files are new, how many have the same path 
but a different content, and how many of these are larger, 
smaller, newer or older. Select a folder to see these files. 
The date is not part of the collection; it is read from the 
disk if the collection has full paths and the file is still 
there.  
With "Keep This Directory" you keep another folder of the 
group. If you uncheck a folder, all its files stay. With 
"Reference Directories..." you can check folders whose files 
should stay in all groups, and you see the changes before 
you confirm them.  
Folders that were copied with their subfolders are shown as 
one folder, even if single files differ. "Minimum share of 
equal files" sets what percentage of the files have to be 
equal. Without "Show only the top directory..." every folder 
is shown alone.  
At the end, two collections are saved: the files to keep and 
the files to delete. Each file is in exactly one of them. A 
file is only on the list to delete if the kept folder has a 
file with the same content. To really delete the files, use 
the list of files to delete with Dangerous Tools - Delete 
Files from List and then Dangerous Tools - Delete Empty 
Directories. Empty files are never on the list to delete. 
Folders that are left with only empty files are removed by 
Delete Empty Directories if you check its option for empty 
files.

Duplicates - File Manager
-------------------------
Select Duplicates » File Manager from the menu. Provide the 
collection file, which is usually prefilled with the current 
file, and choose whether it is the plus list with the files 
to keep or the minus list with the files to delete. You can 
load the other list as well. Both lists need the same 
hashes, and their paths have to be written the same way. A 
file in both lists counts once and is kept.  
In the next window you see the files as a list, in the order 
of the lists, by folder and name or by size, or as a tree 
like in a file manager. A click on "+" keeps a file, "-" 
puts it on the list to delete, and "+ (del dups)" keeps it 
and puts its duplicates on the list to delete. In the tree 
this works for whole folders. The keys + and - change the 
selected rows, and "Undo" takes back the last step.  
The colors show what stays: dark green files are kept, blue 
files are kept together with another duplicate, gray files 
are on the list to delete while a duplicate stays, and red 
files are on the list to delete while no duplicate stays. 
Point at a file to see its duplicates, the kept ones first. 
Duplicates have the same size and hash; empty files have no 
duplicates.  
At the end, the plus list and the minus list are saved. Each 
file is in exactly one of them, and an empty list is not 
saved. Nothing is deleted on the disk. To really delete the 
files, use the minus list with Dangerous Tools - Delete 
Files from List.

Same Path, Different Contents
-----------------------------
A file has only one content. If a collection contains the 
same path several times with a different size or hash, at 
most one of these entries is right. This happens if an old 
and a new collection of the same folder are joined. Add 
Files, Positive Hashing, Negative Hashing, Complete Hashing, 
Find Duplicates, Duplicates by Number, Find Duplicate 
Directories and the File Manager then ask which entry is 
valid. The window shows all entries of each file, and also 
the size and date of the file if the collection has full 
paths and the file is still on the disk. Check the valid 
entry of each file, or use a button to decide for all files 
at once. The other entries are left out of the result. 
Cancel stops the function without a result.

Dangerous Tools - Sync Directories
----------------------------------
Select Dangerous Tools » Sync Directories from the menu. In 
the dialog window, you have to provide a source folder and a 
target folder. Filecalibur will use rsync (robocopy on 
Windows) to copy all new and changed files from the source 
folder to the target folder. If "Delete files..." is 
checked, all files that are absent from the source folder 
are deleted in the target folder. This is useful to sync 
folders between backups. If only a few files changed, 
syncing is much faster than copying the folders. You can 
choose how much is shown during the sync. The command is 
shown at the top of the window and can be copied into a 
script.  
A changed file replaces the one in the target folder, even 
if that one is newer. Overwritten and deleted files do not 
go to the trash. Before the sync starts, a window shows how 
many files will be new, overwritten and deleted, and which 
ones are newer in the target folder. Nothing happens until 
you confirm this. Links are not copied.  
Be extremely careful with this function: If you mix up the 
folders and sync your old backup (now source) to your 
current folder (now target), all changes since the backup 
are lost!

Dangerous Tools - Copy Files from List
--------------------------------------
Select Dangerous Tools » Copy Files from List from the menu. 
In the dialog window, you have to provide the collection 
file, which is usually prefilled with the current file, and 
the folder the files are copied to. Filecalibur copies every 
file of the collection directly into this folder and creates 
no subfolders. For this, the collection needs full paths. 
This is useful to collect files from many folders, for 
example the result of Find Files. The originals stay in 
their place, and the new files keep the modification date.  
No file in the folder is overwritten: If the name photo.jpg 
is taken, the new file is called photo (2).jpg. If there is 
already a file with the same name and the same content, the 
file is not copied again. Filecalibur compares the whole 
content for this, not only size and date. If the copying was 
stopped, just start it again, and only the missing files are 
added.  
Before the start, a window shows the number and size of the 
files and the free space, and you have to confirm this. If 
there is not enough space, nothing is copied. Links, missing 
files and files that no longer have the size from the list 
are not copied, but reported at the end. The optional log 
file shows the old path and the new name of each file.  
Be careful if you want to delete the originals afterwards. 
First check that all files have arrived: Hash the folder and 
compare both collections (see Collection - Complete 
Hashing). No file may be only in the old collection. The 
collection can also contain files that are in the chosen 
folder themselves. Filecalibur warns you of them, because 
deleting the files of the collection would delete them as 
well. In this case, remove this folder from the collection 
first (see Collection - Remove Path).

Dangerous Tools - Delete Files from List
----------------------------------------
Select Dangerous Tools » Delete Files from List from the 
menu. In the dialog window, you have to provide the 
collection file. For safety, and to avoid selecting a wrong 
collection by accident, you also have to provide the path 
where Filecalibur is allowed to delete files. Only files 
inside this folder are deleted, so the collection needs full 
paths. Filecalibur will remove every single file of the 
collection that is inside this folder, not behind a link, 
and still has the size from the list.  
Only the size is compared. The content is not read again, 
and Filecalibur does not check whether a duplicate of a file 
is left. The collection shows the folders at the time of 
hashing. If files were changed, moved or deleted since then, 
make a new collection before you delete anything.  
Before the files are deleted, a window shows how many there 
are, and you have to confirm this. Filecalibur warns you if 
the collection holds the files to keep.  
The files are moved to the trash, so you can still restore 
them. The disk space is only free again after you have 
emptied the trash. If a file cannot be moved to the trash, 
for example because a drive has none, it stays and is 
reported. Windows deletes a file that is too large for the 
trash at once; Filecalibur reports this as well. If you 
select "Delete the files permanently", there is no undo, so 
be extremely careful with it.

Dangerous Tools - Delete Empty Directories
------------------------------------------
Select Dangerous Tools » Delete Empty Directories from the 
menu. In the dialog window, you have to provide a folder. 
Filecalibur will search through all its subfolders and 
delete them if they are empty. With "Simulation (nothing is 
removed, see the log file)", nothing is removed, and the log 
file lists what would be removed. The simulation needs a log 
file.  
This is handy in combination with Delete Files from List. 
After the files are deleted, there may be many empty 
folders, and the folders with files may be hard to find. 
After the removal, only folders with files, links or hidden 
entries remain. If you check "Also remove directories with 
only empty files...", folders that contain only empty files 
are removed as well. The empty files go to the trash first, 
and if that fails, the folder stays.

Examples of Usage
-----------------
In this section, we look at scenarios where Filecalibur 
might be useful.

Backup
------
There are two types of backups in this world: one done with 
advanced programs, the other by copying files to an external 
drive without any special software. The first is usually 
fast, automated and easy, but has the disadvantage that you 
depend on the software to access the files. The second 
approach is easy, but you have to do it yourself, and 
copying huge amounts of data may take quite some time. The 
advantage is that you get a second original of your data, 
which can be used like the first one without any further 
software. 
   
Filecalibur can help with the second type of backup. If you 
don't have any backup on the external drive yet, just copy 
the files with your regular file manager - it's faster than 
rsync. From then on, you just want to transfer the changes 
from your system to your external backup. Here, rsync 
(robocopy on Windows) is much faster and will copy only the 
changed files to your external drive (see Dangerous Tools - 
Sync Directories).  
  
The remaining question is: Are both copies identical? To 
find out, we calculate the hashes of the original 
drive/folder as well as the backup drive/folder (see 
Create Hashes - Calculate Hashes). That takes time, but once 
done, the collection can be saved to the backup drive as 
well. Now we remove the absolute path in both files, so that 
the path/name information of both locations is identical. 
Don't forget to sort the output (see Collection - Modify 
Path). Last, we can compare both files, and the only 
differences should be within the header information (see 
Collection - Compare Files).

Crazy Ultrasafe Backup
----------------------
Imagine we have really valuable data, like pictures of the 
kids when they were young and copies of our diplomas. We 
never ever want to lose any of it. First, we need more than 
one backup drive. The best would be three USB drives from 
different manufacturers (so that one production fault does 
not affect all of them). Store these backups in different 
places and update them one by one. Never bring them together 
in the same place (to avoid losing all of them in a disaster 
like a fire).  
  
The very first backup is performed as described in Backup above. 
Save the result of the hash calculation (the collection file) on 
the drive as well.  
  
Next time we perform a backup, we are really careful. This is 
done in four steps:  
  
1) Is the data we want to copy still OK? We calculate the 
hashes of the source data (see Create Hashes - Calculate 
Hashes). We remove the extra path information (see 
Collection - Modify Path) and do negative hashing with the 
collection file of the old backup (see Collection - Negative 
Hashing). With the current collection as test collection and 
the old backup collection as hash library collection, only 
the new files and the changed files, which will be 
overwritten, are displayed. With the old backup collection 
as test collection and the current collection as hash 
library collection, the old files, which will be deleted in 
the backup, and the changed files, which will be 
overwritten, are displayed. We can also compare the old 
collection with the current version using WinMerge and jump 
from change to change (see Collection - Compare Files). If 
we are happy with the result (no files modified that should 
be identical, no files missing that should be there and only 
new files present which were added by us), we can move to 
the next step.  
  
Steps 2 to 4 are performed for each external drive 
separately:  
  
2) Are there errors in the data on the external drive? The 
answer should be no, so you might skip this step, but it's 
best to catch errors early, before the drive stops working. 
So we calculate the hashes of the drive/folder (see Create 
Hashes - Calculate Hashes). Now we remove the absolute path 
in the file and sort the output (see Collection - Modify 
Path). Finally, we compare the current file with the old 
collection saved on the backup drive (see Collection - 
Compare Files). All differences should be within the header 
information. Otherwise, the backup was changed during 
storage, which is not a good sign. With this step, you have 
also confirmed that the entire backup is still readable 
without errors.  
  
3) Now we sync the data. We use rsync (robocopy on Windows) 
to copy the changes to your external drive (see Dangerous 
Tools - Sync Directories). Be really careful with the source 
and target folders. If you mix them up, you sync your old 
backup to the source folder and lose all new changes.  
  
4) Again, the remaining question is: Is the copy identical? 
To find out, we calculate the hashes of the external 
drive/folder (see Create Hashes - Calculate Hashes), remove 
the absolute path in the file and sort the output (see 
Collection - Modify Path). Now we can compare the collection 
file of the external drive with the original collection 
file, and the only differences should be within the header 
information (see Collection - Compare Files). Don't forget 
to save this file on the external drive for the next backup.  
  
With this backup method, a loss of data is almost 
impossible. The downside is that it takes a few days to get 
things in order, but luckily this is mostly computing time 
and not hands-on time. I do this every 6 months or when I 
have new important data.  

Find Duplicates
---------------
Often there are duplicates because files or folders were 
copied. To find them, calculate the hashes of the folder 
where you expect duplicates in subfolders (see Create 
Hashes - Calculate Hashes). Then keep only the files whose 
hash was found more than once (see Collection - Find 
Duplicates). Now you can go through all duplicates.  
To remove the surplus duplicates, write all equal files 
except the first one and delete the files of this list. If 
whole folders were copied, use Duplicates - Find Duplicate 
Directories instead. It keeps the files of a folder 
together, and you decide which folder stays.

Find Changes
------------
Sometimes you want to know if some files have changed. Maybe 
you want to see which files are changed when you run a 
certain program. You can also use this to see the 
differences between two releases of a software package.  
  
First, calculate the hashes of the drive where you expect 
changes in subfolders and save the collection as "initial" 
(see Create Hashes - Calculate Hashes). Then make the change 
or run the software in question. Calculate the hashes of the 
drive a second time and save the collection as "after" (see 
Create Hashes - Calculate Hashes). Sort the collections to 
get the same file order in both files (see Collection - 
Modify Path) and do negative hashing with the collection 
files "initial" and "after" (see Collection - Negative 
Hashing). With the "after" collection as test collection and 
the "initial" collection as hash library collection, only 
the new files and the changed files are displayed. With the 
"initial" collection as test collection and the "after" 
collection as hash library collection, the deleted files and 
the changed files are displayed. We can also compare both 
collections using WinMerge and jump from change to change 
(see Collection - Compare Files).

Sort the Folder Mess
--------------------
Computers tend to get messy, and users tend to lose control. 
Imagine you have pictures from your last vacation. You 
copied them from your camera to your computer at home. Some 
you renamed, others you modified to change the colors a bit. 
Then you copied them to the computer at work. Some were 
changed there during the lunch break, and some were changed 
at home. A friend gave you some more pictures, which were 
added as well. So how do you sort out this mess when you try 
to merge the folders into one with all the pictures?  
  
First, I would make a copy of all folders to avoid data loss 
in case this goes terribly wrong. Then we calculate the 
hashes of each folder and save the collections (see Create 
Hashes - Calculate Hashes). Then we do positive hashing with 
the "work" collection as test collection and the "camera" 
collection as hash library collection (see Collection - 
Positive Hashing). The resulting collection contains only 
the files of the "work" collection that are identical to the 
ones in the "camera" folder, the unchanged ones. We delete 
them from the "work" folder using the resulting collection 
(see Dangerous Tools - Delete Files from List). If empty 
folders remain, they can be removed as well (see Dangerous 
Tools - Delete Empty Directories). Now the steps are 
repeated with the "home" folder instead of the "work" 
folder. Last, the files remaining in the "home" folder can 
be compared in the same way with the files in the "work" 
folder. As a result, all identical files are gone and only 
the modified or new files remain in their respective 
folders. They still need to be viewed and selected by hand 
to combine them in one folder, but the burden of the 
duplicate files is gone.

Frequently Asked Questions - FAQ
--------------------------------
The file did not change, so why does it have a different 
hash?  
  
Microsoft Word/Excel, graphics and mp3 files contain meta 
information in addition to the content. So the content may 
be identical, but maybe some extra notes in Word or the 
artist name in an mp3 file were changed. If only one bit 
changes, the hash will be totally different.  
  

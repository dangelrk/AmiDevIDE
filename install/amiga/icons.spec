# Workbench-Icons der Installationsschublade (tools/release/amiga_release.py),
# Format siehe tools/release/mkicon.py. Positionen: Mitte des Icons minus 18.
.                          drawer  drawer    win=60,30,560,200
AmigaIDE                   drawer  drawer    win=80,50,440,110 pos=42,6
Install-AmiDevIDE          project install   tool=Installer tt=APPNAME=AmigaIDE tt=MINUSER=AVERAGE tt=DEFUSER=AVERAGE pos=152,6
Uninstall-AmiDevIDE        project uninstall tool=C:IconX tt=WINDOW=CON:0/20/640/200/Uninstall-AmiDevIDE/CLOSE/WAIT pos=282,6
ReadMe                     project doc       tool=SYS:Utilities/MultiView pos=402,6
LICENSE                    project doc       tool=SYS:Utilities/MultiView pos=42,70
THIRD-PARTY-NOTICES        project doc       tool=SYS:Utilities/MultiView pos=172,70
Install-AmiDevIDE.shell    project doc       tool=C:IconX tt=WINDOW=CON:0/20/640/300/Install-AmiDevIDE/CLOSE/WAIT pos=332,70

AmigaIDE/AmigaIDE          tool    ide       stack=65536 pos=42,6
AmigaIDE/AmigaIDE.guide    project guide     tool=SYS:Utilities/MultiView pos=152,6
AmigaIDE/AmigaIDE_english.guide project guide tool=SYS:Utilities/MultiView pos=292,6

# Dieselben Programm-Icons fuer 640x512 und in Farbe (icon.library ab
# OS 3.5) zum Austauschen; die normalen oben sind fuer 640x256
Icons/640x512/AmigaIDE              tool ide:full solo stack=65536 pos=52,6
Icons/RTG/AmigaIDE              tool ide:rtg solo stack=65536 pos=52,6
Icons/640x512              drawer  drawer    win=80,50,220,100 pos=62,6
Icons/RTG                  drawer  drawer    win=80,50,220,100 pos=172,6
Icons                      drawer  drawer    win=80,50,300,100 pos=482,70

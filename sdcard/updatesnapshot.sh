#! /bin/bash
# update the leJOS snapshot with the files from the sdcard project
# Created by Andy Shaw
LJGIT=${LEJOSGIT?"Lejos git repository location LEJOSGIT not set"}
SNAPSHOT=$LJGIT/ev3snapshot

cp ../native/bin/opencv-2411.jar $SNAPSHOT/lib
cp lejosimage.zip $SNAPSHOT/sdcard

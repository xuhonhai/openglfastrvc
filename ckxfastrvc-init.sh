#!/bin/sh

APP_NAME="ckxfastrvc"

export QT_QPA_FONTDIR=/usr/share/fonts/ttf

#
#start ckxfastrvc
#
#export XDG_RUNTIME_DIR=/run/user/0
echo "start $APP_NAME"

if ! pgrep -x "$APP_NAME" > /dev/null; then
    echo "[$(date)] $APP_NAME is not running. Starting it now..."
    /usr/share/ckxfastrvc -platform wayland &
fi

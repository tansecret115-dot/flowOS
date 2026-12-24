AOSP Android 4.0.4 drawables bundled with flowOS
================================================

The PNG files in this directory and its action/, status/, settings/, lock/,
mms/, phone/ and calc/ subdirectories are unmodified drawables from the Android
Open Source Project, android-4.0.4_r2.1:

  packages/apps/Phone, Contacts, Mms, Browser, Calculator, DeskClock,
  Gallery, Music, Settings, Camera, Launcher2
  frameworks/base/core/res/res/drawable-xhdpi
  frameworks/base/packages/SystemUI/res/drawable-xhdpi
  packages/apps/Settings/res/drawable-xhdpi

They are licensed under the Apache License, Version 2.0 (see
assets/licenses/Apache-2.0.txt). They are used as launcher icons, status-bar and
notification icons, action-bar icons (including media transport), Settings
preference glyphs, lock-screen and incoming-call target drawables, launcher
search/voice icons, and the Android 4.0.4 Mms, Phone/Contacts dialer and
Calculator artwork:

  mms/    msg_bubble_left/right, ic_contact_picture, ic_dialog_attach,
          ic_menu_msg_compose/attachment/call/search/trash, ic_attach_* icons,
          ic_send_holo_light, ic_sms_mms_delivered/pending/details,
          ic_list_alert_sms_failed, ic_attachment_universal_small
  phone/  dial_num_*_wht (180x125), dialpad icons/tabs, ic_dial_action_call/
          delete/search, ic_menu_overflow, ic_call_incoming/outgoing/missed,
          ic_end_call, ic_mute/dialpad/speakerphone/hold/add_contact, default
          contact pictures, picture_unknown and in-call handle
  calc/   btn_keyboard_key_{light,dark}_{normal,pressed}_holo 9-patch keys and
          ic_menu_overflow
  lock/   ic_lockscreen_answer/decline/text normal/activated/focused targets
          in addition to the lock-screen handle and unlock/camera targets.

flowOS-specific icons (flowos-*.png, files, APK Installer, About flowOS and
custom widget/illustration art) are original artwork created for this project.
flowOS is an independent operating system and is not affiliated with or
endorsed by Google.

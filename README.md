# This is the SourceMod version of the leaked Portal 2 code.

This repository is primarily limited to compilations intended for use with your mod, designed to be run using the **Portal 2 Engine Branch**.

It is therefore not necessary to include the entire branch to get a **Portal 2 mod** working. 

> [!NOTE]
> The projects are built using **Visual Studio 2010** and will be upgraded to **Visual Studio 2022**. Compilation works as is, and the output will appear in your mod's `bin` folder as soon as you launch **Portal 2**.

This version will include `NoWorkshop` in the *gameinfo.txt* file, which will prevent the downloading of maps from the **Workshop**.

# with the Portal 2 VR branch

Add `-vr` at launch to start VR mode, you will need to download ***openvr.dll*** and place it in the **Portal 2** `bin` folder.

the code taken from this repository by Gistix : https://github.com/Gistix/portal2vr
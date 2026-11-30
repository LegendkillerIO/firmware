#include "ProjectorBGone.h"
#include "TV-B-Gone.h" // for checkIrTxPin()
#include "core/display.h"
#include "core/sd_functions.h"
#include "modules/ir/custom_ir.h"
#include "modules/ir/ir_utils.h"
#include <LittleFS.h>
#include <SD.h>

static const char *PATH_SD = "/BruceIR/projectors.ir";
static const char *PATH_LITTLEFS = "/projectors.ir";

void StartProjectorBGone() {
    checkIrTxPin();

    FS *fs = NULL;
    String path;

    if (setupSdCard() && SD.exists(PATH_SD)) {
        fs = &SD;
        path = PATH_SD;
    } else if (LittleFS.exists(PATH_LITTLEFS)) {
        fs = &LittleFS;
        path = PATH_LITTLEFS;
    } else {
        displayRedStripe("No projectors.ir found");
        delay(1200);
        displayTextLine("Put a Flipper .ir pack at");
        delay(1200);
        displayTextLine(PATH_SD);
        delay(2000);
        return;
    }

    displayTextLine("Spamming " + path + "...");
    txIrFile(fs, path);
    displayTextLine("Done");
    delay(1000);
}

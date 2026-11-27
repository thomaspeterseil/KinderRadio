#ifndef dsp_full_loc
#define dsp_full_loc
#include <pgmspace.h>
/*************************************************************************************
    HOWTO:
    Copy this file to yoRadio/locale/displayL10n_custom.h
    and modify it
*************************************************************************************/
const char mon[] PROGMEM = "mo";
const char tue[] PROGMEM = "di";
const char wed[] PROGMEM = "mi";
const char thu[] PROGMEM = "don";
const char fri[] PROGMEM = "fr";
const char sat[] PROGMEM = "sa";
const char sun[] PROGMEM = "so";

const char monf[] PROGMEM = "montag";
const char tuef[] PROGMEM = "dienstag";
const char wedf[] PROGMEM = "mittwoch";
const char thuf[] PROGMEM = "donnerstag";
const char frif[] PROGMEM = "freitag";
const char satf[] PROGMEM = "samstag";
const char sunf[] PROGMEM = "sonntag";

const char jan[] PROGMEM = "januar";
const char feb[] PROGMEM = "februar";
const char mar[] PROGMEM = "märz";
const char apr[] PROGMEM = "april";
const char may[] PROGMEM = "mai";
const char jun[] PROGMEM = "juni";
const char jul[] PROGMEM = "juli";
const char aug[] PROGMEM = "august";
const char sep[] PROGMEM = "september";
const char octt[] PROGMEM = "oktober";
const char nov[] PROGMEM = "november";
const char decc[] PROGMEM = "dezember";

const char wn_N[]      PROGMEM = "N";
const char wn_NNE[]    PROGMEM = "NON";
const char wn_NE[]     PROGMEM = "NO";
const char wn_ENE[]    PROGMEM = "ONO";
const char wn_E[]      PROGMEM = "O";
const char wn_ESE[]    PROGMEM = "OSO";
const char wn_SE[]     PROGMEM = "OS";
const char wn_SSE[]    PROGMEM = "SOS";
const char wn_S[]      PROGMEM = "S";
const char wn_SSW[]    PROGMEM = "SWS";
const char wn_SW[]     PROGMEM = "SW";
const char wn_WSW[]    PROGMEM = "WSW";
const char wn_W[]      PROGMEM = "W";
const char wn_WNW[]    PROGMEM = "WNW";
const char wn_NW[]     PROGMEM = "NW";
const char wn_NNW[]    PROGMEM = "NWN";

const char* const dow[]     PROGMEM = { sun, mon, tue, wed, thu, fri, sat };
const char* const dowf[]    PROGMEM = { sunf, monf, tuef, wedf, thuf, frif, satf };
const char* const mnths[]   PROGMEM = { jan, feb, mar, apr, may, jun, jul, aug, sep, octt, nov, decc };
const char* const wind[]    PROGMEM = { wn_N, wn_NNE, wn_NE, wn_ENE, wn_E, wn_ESE, wn_SE, wn_SSE, wn_S, wn_SSW, wn_SW, wn_WSW, wn_W, wn_WNW, wn_NW, wn_NNW, wn_N };

const char    const_PlReady[]    PROGMEM = "[bereit]";
const char  const_PlStopped[]    PROGMEM = "[gestoppt]";
const char  const_PlConnect[]    PROGMEM = "[verbinden]";
const char  const_DlgVolume[]    PROGMEM = "lautstärke";
const char    const_DlgLost[]    PROGMEM = "* signal verloren *";
const char  const_DlgUpdate[]    PROGMEM = "* aktualisierung *";
const char const_DlgNextion[]    PROGMEM = "* NEXTION *";
const char const_getWeather[]    PROGMEM = "";
const char  const_waitForSD[]    PROGMEM = "INDEX SD";

const char        apNameTxt[]    PROGMEM = "name AP";
const char        apPassTxt[]    PROGMEM = "passwort";
const char       bootstrFmt[]    PROGMEM = "verbinden %s";
const char        apSettFmt[]    PROGMEM = "WLAN Einstellungen: http://%s/wlan";
#if EXT_WEATHER
const char       weatherFmt[]    PROGMEM = "%s, %.1f\011C \007 gefühl temperatur: %.1f\011C \007 druck: %d hPa \007 luftfeuchtigkeit: %s%% \007 wind: %.1f m/s [%s]";
#else
const char       weatherFmt[]    PROGMEM = "%s, %.1f\011C \007 Druck: %d hPa \007 Luftfeuchtigkeit: %s%%";
#endif
const char     weatherUnits[]    PROGMEM = "metric";   /* standard, metric, imperial */
const char      weatherLang[]    PROGMEM = "de";       /* https://openweathermap.org/current#multi */

#endif

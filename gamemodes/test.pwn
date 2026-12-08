// pruebas de easyconfig.inc. necesita la carpeta scriptfiles/config/ y el plugin json.
#include <a_samp>
#include <json>
#include "../easyconfig.inc"

#define TEST_FILE "easyconfig_test"

static s_Passed, s_Failed;

stock Check(bool:ok, line)
{
    if(ok) {
        s_Passed++;
    } else {
        s_Failed++;
        printf("[test] FALLO linea %d", line);
    }
}

main() {}

public OnGameModeInit()
{
    fremove("config/" TEST_FILE ".json");

    // nombres invalidos
    Check(cfg_File("") == INVALID_CONFIG, __line);
    Check(cfg_File("este_nombre_es_demasiado_largo_para_easyconfig") == INVALID_CONFIG, __line);

    // archivo nuevo: se crea vacio
    new Config:cfg = cfg_File(TEST_FILE);
    Check(cfg_IsValid(cfg), __line);
    Check(bool:fexist("config/" TEST_FILE ".json"), __line);
    Check(cfg_File(TEST_FILE) == cfg, __line); // mismo archivo, mismo id

    new name[MAX_CONFIG_FILE_NAME];
    Check(cfg_GetName(cfg, name) && !strcmp(name, TEST_FILE), __line);

    // campos ausentes con default: se usan y se escriben
    new i, Float:f, bool:b, s[32];
    Check(cfg_GetInt(cfg, "psync_slap_filter_hoursplayed", i, 10) && i == 10, __line);
    Check(cfg_GetFloat(cfg, "psync_slap_maxdist", f, 50.5) && f == 50.5, __line);
    Check(cfg_GetBool(cfg, "psync_slap_enabled", b, false) && b == false, __line);
    Check(cfg_GetString(cfg, "kick_message", s, "Fuiste expulsado") && !strcmp(s, "Fuiste expulsado"), __line);
    Check(cfg_GetInt(cfg, "zero_default", i, 0) && i == 0, __line); // 0 es un default valido
    Check(cfg_GetString(cfg, "empty_default", s, "") && s[0] == EOS, __line); // "" tambien
    Check(cfg_HasField(cfg, "psync_slap_enabled"), __line);

    // ya existen: el default no pisa el valor guardado
    Check(cfg_GetInt(cfg, "psync_slap_filter_hoursplayed", i, 99) && i == 10, __line);
    Check(cfg_GetBool(cfg, "psync_slap_enabled", b, true) && b == false, __line);

    // ausente sin default: false y output intacto
    i = 1234;
    Check(!cfg_GetInt(cfg, "no_existe", i) && i == 1234, __line);
    Check(!cfg_HasField(cfg, "no_existe"), __line);

    // tipo incorrecto: false, se usa el default y el archivo no cambia
    cfg_SetString(cfg, "texto", "hola");
    Check(!cfg_GetInt(cfg, "texto", i, 7) && i == 7, __line);
    Check(cfg_GetString(cfg, "texto", s) && !strcmp(s, "hola"), __line);

    // un int en el archivo se puede leer como float
    cfg_SetInt(cfg, "entero", 3);
    Check(cfg_GetFloat(cfg, "entero", f) && f == 3.0, __line);

    // persistencia: cerrar, reabrir y releer
    Check(cfg_Close(cfg), __line);
    Check(!cfg_IsValid(cfg), __line);
    Check(!cfg_GetInt(cfg, "psync_slap_filter_hoursplayed", i, 5) && i == 5, __line); // config invalida: false + default

    cfg = cfg_File(TEST_FILE);
    Check(cfg_GetInt(cfg, "psync_slap_filter_hoursplayed", i) && i == 10, __line);
    Check(cfg_GetFloat(cfg, "psync_slap_maxdist", f) && f == 50.5, __line);
    Check(cfg_GetString(cfg, "kick_message", s) && !strcmp(s, "Fuiste expulsado"), __line);

    // reload: un cambio hecho a mano en el archivo se lee de nuevo
    new File:handle = fopen("config/" TEST_FILE ".json", io_write);
    fwrite(handle, "{\"psync_slap_filter_hoursplayed\": 42}");
    fclose(handle);
    Check(cfg_Reload(cfg), __line);
    Check(cfg_GetInt(cfg, "psync_slap_filter_hoursplayed", i) && i == 42, __line);
    Check(!cfg_HasField(cfg, "kick_message"), __line);

    // reload con JSON invalido: falla y conserva lo anterior
    handle = fopen("config/" TEST_FILE ".json", io_write);
    fwrite(handle, "{ esto no es json");
    fclose(handle);
    Check(!cfg_Reload(cfg), __line);
    Check(cfg_GetInt(cfg, "psync_slap_filter_hoursplayed", i) && i == 42, __line);

    // abrir un archivo con JSON invalido falla
    cfg_Close(cfg);
    Check(cfg_File(TEST_FILE) == INVALID_CONFIG, __line);

    fremove("config/" TEST_FILE ".json");

    printf("[test] easyconfig: %d ok, %d fallidas", s_Passed, s_Failed);
    SendRconCommand("exit");
    return 1;
}

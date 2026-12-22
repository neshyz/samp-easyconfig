/*
    Pruebas de easyconfig.inc, con comandos para editar configuraciones a mano:
    - en la consola, comandos RCON (cmd_rcon.inc; cfg_help los lista).
    - en el juego, /cfg con dialogos (modulo easyconfig_editor.inc; requiere /rcon login).

    Necesita la carpeta scriptfiles/config/, los plugins json, sscanf y pawncmd, y el filterscript rcon_fix.

    Al iniciar corre las pruebas y deja el servidor abierto. Compilado con TEST_EXIT=1 sale al terminar las pruebas.
*/
#include <a_samp>
#include <json>
#include <sscanf2>
#include <Pawn.CMD>
#include <easyDialog>
#include "../easyconfig.inc"
#include "../easyconfig_editor.inc"

#include "cmd_rcon.inc"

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

#define FIELDS_FILE "easyconfig_test_fields"

// recorrer campos y tipos (cfg_GetFieldCount, cfg_GetFieldName, cfg_GetFieldType)
TestFields()
{
    fremove("config/" FIELDS_FILE ".json");

    new Config:root = cfg_File(FIELDS_FILE), Config:x, name[32];

    Check(cfg_GetFieldCount(root) == 0, __line);
    Check(!cfg_GetFieldName(root, 0, name), __line);

    cfg_SetInt(root, "i", 1);
    cfg_SetFloat(root, "f", 1.5);
    cfg_SetFloat(root, "f_entero", 3.0); // escrito como float, sigue siendo float aunque no tenga decimales
    cfg_SetBool(root, "b", true);
    cfg_SetString(root, "s", "hola");
    cfg_GetNode(root, "o", x);

    Check(cfg_GetFieldCount(root) == 6, __line);
    Check(cfg_GetFieldType(root, "i") == CFG_TYPE_INT, __line);
    Check(cfg_GetFieldType(root, "f") == CFG_TYPE_FLOAT, __line);
    Check(cfg_GetFieldType(root, "f_entero") == CFG_TYPE_FLOAT, __line);
    Check(cfg_GetFieldType(root, "b") == CFG_TYPE_BOOL, __line);
    Check(cfg_GetFieldType(root, "s") == CFG_TYPE_STRING, __line);
    Check(cfg_GetFieldType(root, "o") == CFG_TYPE_OBJECT, __line);
    Check(cfg_GetFieldType(root, "no_existe") == CFG_TYPE_NONE, __line);

    // cada indice da un campo distinto que existe (el orden depende de la version del plugin)
    new found;
    for(new i, count = cfg_GetFieldCount(root); i < count; i++) {
        if(cfg_GetFieldName(root, i, name) && cfg_HasField(root, name)) {
            found++;
        }
    }
    Check(found == 6, __line);
    Check(!cfg_GetFieldName(root, 6, name) && !cfg_GetFieldName(root, -1, name), __line);

    // arrays y null solo se pueden escribir a mano en el archivo
    new File:handle = fopen("config/" FIELDS_FILE ".json", io_write);
    fwrite(handle, "{\"a\": [1, 2], \"n\": null, \"e\": 7.0}");
    fclose(handle);
    cfg_Reload(root);
    Check(cfg_GetFieldType(root, "a") == CFG_TYPE_ARRAY, __line);
    Check(cfg_GetFieldType(root, "n") == CFG_TYPE_NULL, __line);
    Check(cfg_GetFieldType(root, "e") == CFG_TYPE_FLOAT, __line); // 7.0 en el archivo es float
    Check(cfg_GetFieldCount(root) == 3, __line);

    // configuracion invalida
    Check(cfg_GetFieldCount(INVALID_CONFIG) == 0, __line);
    Check(cfg_GetFieldType(INVALID_CONFIG, "a") == CFG_TYPE_NONE, __line);
    Check(!cfg_GetFieldName(INVALID_CONFIG, 0, name), __line);

    cfg_Close(root);
    fremove("config/" FIELDS_FILE ".json");
}

#define ARRAYS_FILE "easyconfig_test_arrays"

// arrays de texto (cfg_GetArrayLength, cfg_GetArrayString, cfg_ClearArray, cfg_AppendArrayString)
TestArrays()
{
    fremove("config/" ARRAYS_FILE ".json");

    new Config:root = cfg_File(ARRAYS_FILE), Config:sub, text[32];

    // campo inexistente
    Check(cfg_GetArrayLength(root, "lista") == -1, __line);
    Check(!cfg_GetArrayString(root, "lista", 0, text) && text[0] == EOS, __line);

    // append crea el array
    Check(cfg_AppendArrayString(root, "lista", "uno"), __line);
    Check(cfg_GetFieldType(root, "lista") == CFG_TYPE_ARRAY, __line);
    Check(cfg_AppendArrayString(root, "lista", "dos", false), __line);
    Check(cfg_AppendArrayString(root, "lista", "tres", false), __line);
    Check(cfg_Save(root), __line);
    Check(cfg_GetArrayLength(root, "lista") == 3, __line);
    Check(cfg_GetArrayString(root, "lista", 0, text) && !strcmp(text, "uno"), __line);
    Check(cfg_GetArrayString(root, "lista", 2, text) && !strcmp(text, "tres"), __line);

    // indices fuera de rango
    Check(!cfg_GetArrayString(root, "lista", 3, text) && text[0] == EOS, __line);
    Check(!cfg_GetArrayString(root, "lista", -1, text), __line);

    // se guardo en el archivo
    cfg_Reload(root);
    Check(cfg_GetArrayLength(root, "lista") == 3, __line);

    // clear deja el array vacio
    Check(cfg_ClearArray(root, "lista"), __line);
    Check(cfg_GetArrayLength(root, "lista") == 0, __line);

    // otro tipo: append falla, clear lo pisa
    cfg_SetInt(root, "numero", 5);
    Check(cfg_GetArrayLength(root, "numero") == -1, __line);
    Check(!cfg_AppendArrayString(root, "numero", "x"), __line);
    Check(cfg_ClearArray(root, "numero"), __line);
    Check(cfg_GetArrayLength(root, "numero") == 0, __line);

    // elementos que no son strings
    new File:handle = fopen("config/" ARRAYS_FILE ".json", io_write);
    fwrite(handle, "{\"mixta\": [\"a\", 1, null]}");
    fclose(handle);
    cfg_Reload(root);
    Check(cfg_GetArrayLength(root, "mixta") == 3, __line);
    Check(cfg_GetArrayString(root, "mixta", 0, text) && !strcmp(text, "a"), __line);
    Check(!cfg_GetArrayString(root, "mixta", 1, text) && text[0] == EOS, __line);
    Check(!cfg_GetArrayString(root, "mixta", 2, text), __line);

    // dentro de una sub-configuracion
    cfg_GetNode(root, "sub", sub);
    Check(cfg_AppendArrayString(sub, "puntos", "1.0 2.0 3.0"), __line);
    cfg_Reload(root);
    cfg_GetNode(root, "sub", sub);
    Check(cfg_GetArrayString(sub, "puntos", 0, text) && !strcmp(text, "1.0 2.0 3.0"), __line);

    // configuracion invalida
    Check(cfg_GetArrayLength(INVALID_CONFIG, "lista") == -1, __line);
    Check(!cfg_GetArrayString(INVALID_CONFIG, "lista", 0, text), __line);
    Check(!cfg_ClearArray(INVALID_CONFIG, "lista"), __line);
    Check(!cfg_AppendArrayString(INVALID_CONFIG, "lista", "x"), __line);

    cfg_Close(root);
    fremove("config/" ARRAYS_FILE ".json");
}

#define CALLBACKS_FILE "easyconfig_test_callbacks"

static s_RootCalls, s_SubCalls, bool:s_NestedReloadOk;

forward Test_OnRootReload();
public Test_OnRootReload()
{
    s_RootCalls++;

    // un reload desde un callback no vuelve a llamar callbacks: si lo hiciera, esto no terminaria
    new Config:root = cfg_File(CALLBACKS_FILE);
    s_NestedReloadOk = cfg_Reload(root);
    return 1;
}

forward Test_OnSubReload();
public Test_OnSubReload()
{
    s_SubCalls++;
    return 1;
}

// callbacks de recarga (cfg_SetCallback, cfg_GetCallback y cfg_Reload)
TestCallbacks()
{
    fremove("config/" CALLBACKS_FILE ".json");

    new Config:root = cfg_File(CALLBACKS_FILE), Config:sub, Config:other, text[CFG_MAX_CALLBACK];

    // sin callback
    Check(!cfg_GetCallback(root, text) && text[0] == EOS, __line);
    Check(cfg_Reload(root), __line);
    Check(s_RootCalls == 0, __line);

    // se escribe en "_EASYCONFIG" y se guarda
    Check(cfg_SetCallback(root, "Test_OnRootReload"), __line);
    Check(cfg_GetFieldType(root, CFG_INTERNAL_FIELD) == CFG_TYPE_OBJECT, __line);
    Check(cfg_GetCallback(root, text) && !strcmp(text, "Test_OnRootReload"), __line);

    // una sub-configuracion con su propio callback, y otra con el mismo que el archivo (no se repite)
    cfg_GetNode(root, "sub", sub);
    Check(cfg_SetCallback(sub, "Test_OnSubReload"), __line);
    cfg_GetNode(root, "otra", other);
    Check(cfg_SetCallback(other, "Test_OnRootReload"), __line);

    Check(cfg_Reload(root), __line);
    Check(s_RootCalls == 1 && s_SubCalls == 1, __line);
    Check(s_NestedReloadOk, __line);

    // el reload de una sub-configuracion recarga el archivo entero: llama a todos
    Check(cfg_Reload(sub), __line);
    Check(s_RootCalls == 2 && s_SubCalls == 2, __line);

    // sin runCallbacks no se llama ninguno
    Check(cfg_Reload(root, false), __line);
    Check(s_RootCalls == 2 && s_SubCalls == 2, __line);

    // un callback que no es una funcion publica se avisa y se saltea
    Check(cfg_SetCallback(sub, "NoExiste"), __line);
    Check(cfg_Reload(root), __line);
    Check(s_RootCalls == 3 && s_SubCalls == 2, __line);

    // con "_EASYCONFIG" abierto como sub-configuracion se escribe en ella
    new Config:internal;
    cfg_GetNode(root, CFG_INTERNAL_FIELD, internal);
    Check(cfg_SetCallback(root, "Test_OnSubReload"), __line);
    Check(cfg_GetString(internal, "callback", text) && !strcmp(text, "Test_OnSubReload"), __line);
    cfg_Reload(root, false);
    Check(cfg_GetCallback(root, text) && !strcmp(text, "Test_OnSubReload"), __line);

    // "_EASYCONFIG" de otro tipo: no hay callback y el setter falla
    cfg_Close(internal);
    cfg_SetInt(root, CFG_INTERNAL_FIELD, 1);
    Check(!cfg_GetCallback(root, text), __line);
    Check(!cfg_SetCallback(root, "Test_OnRootReload"), __line);

    // configuracion invalida
    Check(!cfg_GetCallback(INVALID_CONFIG, text), __line);
    Check(!cfg_SetCallback(INVALID_CONFIG, "Test_OnRootReload"), __line);

    cfg_Close(root);
    fremove("config/" CALLBACKS_FILE ".json");
}

#define NODES_FILE "easyconfig_test_nodes"

// sub-configuraciones (cfg_GetNode)
TestNodes()
{
    fremove("config/" NODES_FILE ".json");

    new Config:root = cfg_File(NODES_FILE), Config:ac, Config:ps, Config:x, i, bool:b, s[32];

    // objeto ausente: se crea vacio y se escribe
    Check(cfg_GetNode(root, "anticheat", ac) && cfg_IsValid(ac), __line);
    Check(cfg_HasField(root, "anticheat"), __line);
    Check(cfg_GetParent(ac) == root && cfg_GetParent(root) == INVALID_CONFIG, __line);
    Check(cfg_GetName(ac, s) && !strcmp(s, "anticheat"), __line);
    Check(cfg_GetNode(root, "anticheat", x) && x == ac, __line); // mismo objeto, mismo id

    // defaults dentro de la sub-configuracion, y una sub-configuracion anidada
    Check(cfg_GetInt(ac, "maxdist", i, 10) && i == 10, __line);
    Check(cfg_GetNode(ac, "psync", ps), __line);
    Check(cfg_GetBool(ps, "enabled", b, true) && b, __line);

    // como en un logger: varias sub-configuraciones hermanas en un loop
    new const names[][] = {"connections", "commands", "anticheat_log"};
    new Config:children[sizeof(names)];
    for(new n; n < sizeof(names); n++) {
        Check(cfg_GetNode(root, names[n], children[n]), __line);
        Check(cfg_GetInt(children[n], "level", i, n) && i == n, __line);
    }
    cfg_SetString(children[0], "prefix", "[con]");

    // errores
    cfg_SetInt(root, "numero", 5);
    Check(!cfg_GetNode(root, "numero", x) && x == INVALID_CONFIG, __line); // no es un objeto
    Check(!cfg_GetNode(root, "no_existe", x, false) && !cfg_HasField(root, "no_existe"), __line);
    Check(!cfg_GetNode(root, "", x), __line);
    Check(!cfg_GetNode(INVALID_CONFIG, "anticheat", x), __line);

    // cerrar el archivo cierra sus sub-configuraciones
    Check(cfg_Close(root), __line);
    Check(!cfg_IsValid(ac) && !cfg_IsValid(ps) && !cfg_IsValid(children[2]), __line);

    // todo llego al archivo, incluidas las escrituras de hermanas y anidadas
    root = cfg_File(NODES_FILE);
    Check(cfg_GetNode(root, "anticheat", ac) && cfg_GetInt(ac, "maxdist", i) && i == 10, __line);
    Check(cfg_GetNode(ac, "psync", ps) && cfg_GetBool(ps, "enabled", b) && b, __line);
    Check(cfg_GetNode(root, "commands", x) && cfg_GetInt(x, "level", i) && i == 1, __line);
    Check(cfg_GetNode(root, "connections", x) && cfg_GetString(x, "prefix", s) && !strcmp(s, "[con]"), __line);
    Check(cfg_GetInt(root, "numero", i) && i == 5, __line);

    // reload desde una sub-configuracion: se relee el archivo entero y se actualizan las sub-configuraciones
    new File:handle = fopen("config/" NODES_FILE ".json", io_write);
    fwrite(handle, "{\"anticheat\": {\"maxdist\": 77}}");
    fclose(handle);
    Check(cfg_Reload(ps), __line);
    Check(cfg_IsValid(ac) && cfg_IsValid(ps), __line);
    Check(cfg_GetInt(ac, "maxdist", i) && i == 77, __line);
    Check(!cfg_HasField(ps, "enabled"), __line); // "psync" ya no esta: queda vacio
    Check(!cfg_HasField(root, "numero"), __line);
    Check(cfg_GetBool(ps, "enabled", b, false) && !b, __line); // el default se vuelve a escribir

    cfg_Close(root);
    root = cfg_File(NODES_FILE);
    Check(cfg_GetNode(root, "anticheat", ac) && cfg_GetNode(ac, "psync", ps) && cfg_GetBool(ps, "enabled", b) && !b, __line);
    Check(cfg_GetInt(ac, "maxdist", i) && i == 77, __line);

    cfg_Close(root);
    // fremove("config/" NODES_FILE ".json");
}

RunTests()
{
    s_Passed = 0;
    s_Failed = 0;

    // configuraciones abiertas por comandos antes de las pruebas no cuentan como fugas
    new nodesBefore = JSON_CountNodes();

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

    TestNodes();
    TestFields();
    TestArrays();
    TestCallbacks();

    // con las pruebas cerradas no tiene que quedar ningun nodo vivo de mas en pawn-json
    Check(JSON_CountNodes() == nodesBefore, __line);

    printf("[test] easyconfig: %d ok, %d fallidas", s_Passed, s_Failed);
}

public OnGameModeInit()
{
    RunTests();

    #if defined TEST_EXIT
        SendRconCommand("exit");
    #else
        print("[cmd] escribir cfg_help para ver los comandos de configuracion");
    #endif

    // para poder spawnear y usar /cfg
    AddPlayerClass(0, 1958.33, 1343.12, 15.36, 269.15, 0, 0, 0, 0, 0, 0);
    return 1;
}

public OnPlayerConnect(playerid)
{
    SendClientMessage(playerid, CFG_EDITOR_COLOR_INFO, "[cfg] /rcon login <clave> y despues /cfg [ruta] para ver y editar configuraciones.");
    return 1;
}

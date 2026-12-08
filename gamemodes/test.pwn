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
    fremove("config/" NODES_FILE ".json");
}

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

    TestNodes();

    // con todo cerrado no tiene que quedar ningun nodo vivo en pawn-json
    Check(JSON_CountNodes() == 0, __line);

    printf("[test] easyconfig: %d ok, %d fallidas", s_Passed, s_Failed);
    SendRconCommand("exit");
    return 1;
}

/*
    Pruebas de easyconfig.inc y comandos RCON para editar configuraciones desde la consola.
    Necesita la carpeta scriptfiles/config/, los plugins json y sscanf, y el filterscript rcon_fix.

    Al iniciar corre las pruebas y deja el servidor abierto (escribir cfg_help en la consola).
    Compilado con TEST_EXIT=1 sale al terminar las pruebas.
*/
#include <a_samp>
#include <json>
#include <sscanf2>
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
    return 1;
}


/*
    COMANDOS RCON

    Las configuraciones se nombran con una ruta: "archivo" o "archivo.clave.clave" para sub-configuraciones.
    cfg_create y cfg_set crean lo que falte; el resto de los comandos no crea archivos ni objetos.
*/

// los formatos de sscanf repiten estos tamanios a mano (s[128], s[64], ...): sscanf 2.8.3 no soporta s[*]
#define CMD_MAX_PATH    (128)
#define CMD_MAX_FIELD   (64)
#define CMD_MAX_VALUE   (256)

enum E_CMD_TYPE {
    CMD_TYPE_INVALID,
    CMD_TYPE_INT,
    CMD_TYPE_FLOAT,
    CMD_TYPE_BOOL,
    CMD_TYPE_STRING
}

static E_CMD_TYPE:Cmd_ParseType(const type[])
{
    if(!strcmp(type, "int", true))      return CMD_TYPE_INT;
    if(!strcmp(type, "float", true))    return CMD_TYPE_FLOAT;
    if(!strcmp(type, "bool", true))     return CMD_TYPE_BOOL;
    if(!strcmp(type, "string", true))   return CMD_TYPE_STRING;

    printf("[cmd] tipo invalido \"%s\" (int, float, bool o string)", type);
    return CMD_TYPE_INVALID;
}

// "true"/"1" o "false"/"0"
static bool:Cmd_ParseBool(const value[], &bool:output)
{
    if(!strcmp(value, "true", true) || !strcmp(value, "1")) {
        output = true;
        return true;
    }
    if(!strcmp(value, "false", true) || !strcmp(value, "0")) {
        output = false;
        return true;
    }
    return false;
}

// abre la configuracion de una ruta "archivo.clave.clave". con create = false no crea nada que no exista.
// con quiet = true no imprime por que fallo (lo usa cfg_create para saber si la ruta ya existia).
static Config:Cmd_ResolvePath(const path[], bool:create, bool:quiet = false)
{
    new part[MAX_CONFIG_FILE_NAME], file[CMD_MAX_PATH], start, end, len = strlen(path), Config:config = INVALID_CONFIG;

    do {
        end = strfind(path, ".", false, start);
        if(end == -1) {
            end = len;
        }

        if(end - start <= 0 || end - start >= MAX_CONFIG_FILE_NAME) {
            if(!quiet) printf("[cmd] ruta invalida \"%s\": cada parte tiene entre 1 y %d caracteres", path, MAX_CONFIG_FILE_NAME - 1);
            return INVALID_CONFIG;
        }
        strmid(part, path, start, end);

        if(config == INVALID_CONFIG) {
            format(file, sizeof(file), CFG_DIRECTORY "%s" CFG_EXTENSION, part);
            if(!create && !fexist(file)) {
                if(!quiet) printf("[cmd] no existe el archivo \"%s\"", file);
                return INVALID_CONFIG;
            }

            config = cfg_File(part);
            if(config == INVALID_CONFIG) {
                return INVALID_CONFIG;
            }
        }
        else if(!cfg_GetNode(config, part, config, create)) {
            if(!quiet) printf("[cmd] \"%s\" no existe o no es un objeto", part);
            return INVALID_CONFIG;
        }

        start = end + 1;
    } while(start < len);

    return config;
}

// nombre completo de una configuracion abierta, como en las rutas ("archivo.clave")
static Cmd_GetFullName(Config:config, output[], const size = sizeof(output))
{
    new name[MAX_CONFIG_FILE_NAME], Config:parent = cfg_GetParent(config);

    if(parent != INVALID_CONFIG) {
        Cmd_GetFullName(parent, output, size);
        strcat(output, ".", size);
    } else {
        output[0] = EOS;
    }

    cfg_GetName(config, name);
    strcat(output, name, size);
}

static Cmd_Help()
{
    print("[cmd] comandos de configuracion (ruta = archivo o archivo.clave.clave):");
    print("  cfg_list                                  configuraciones abiertas");
    print("  cfg_create <ruta>                         crea el archivo o los objetos que falten");
    print("  cfg_cat <archivo>                         muestra el archivo .json");
    print("  cfg_get <ruta> <tipo> <campo>             lee un campo (tipo: int, float, bool, string)");
    print("  cfg_set <ruta> <tipo> <campo> <valor>     escribe un campo, crea lo que falte");
    print("  cfg_has <ruta> <campo>                    indica si el campo existe");
    print("  cfg_reload <ruta>                         relee el archivo");
    print("  cfg_close <ruta>                          cierra la configuracion y sus sub-configuraciones");
    print("  cfg_test                                  corre las pruebas");
}

static Cmd_List()
{
    new name[CMD_MAX_PATH], count;

    for(new Config:i; i < Config:MAX_CONFIG_FILES; i++) {
        if(!cfg_IsValid(i)) {
            continue;
        }

        Cmd_GetFullName(i, name);
        printf("  %d: %s", _:i, name);
        count++;
    }
    printf("[cmd] %d configuraciones abiertas", count);
}

static Cmd_Cat(const params[])
{
    new name[MAX_CONFIG_FILE_NAME], file[CMD_MAX_PATH], line[CMD_MAX_VALUE];
    if(sscanf(params, "s[32]", name)) {
        print("[cmd] uso: cfg_cat <archivo>");
        return;
    }

    format(file, sizeof(file), CFG_DIRECTORY "%s" CFG_EXTENSION, name);

    new File:handle = fopen(file, io_read);
    if(!handle) {
        printf("[cmd] no se pudo abrir \"%s\"", file);
        return;
    }

    printf("[cmd] %s:", file);
    while(fread(handle, line)) {
        // fread deja el salto de linea al final
        for(new i = strlen(line) - 1; i >= 0 && (line[i] == '\n' || line[i] == '\r'); i--) {
            line[i] = EOS;
        }
        print(line);
    }
    fclose(handle);
}

static Cmd_Get(const params[])
{
    new path[CMD_MAX_PATH], type[8], field[CMD_MAX_FIELD];
    if(sscanf(params, "s[128]s[8]s[64]", path, type, field)) {
        print("[cmd] uso: cfg_get <ruta> <tipo> <campo>");
        return;
    }

    new E_CMD_TYPE:t = Cmd_ParseType(type);
    if(t == CMD_TYPE_INVALID) {
        return;
    }

    new Config:config = Cmd_ResolvePath(path, false);
    if(config == INVALID_CONFIG) {
        return;
    }

    // sin default: si el campo falta o es de otro tipo, easyconfig imprime el motivo
    switch(t) {
        case CMD_TYPE_INT: {
            new value;
            if(cfg_GetInt(config, field, value)) printf("[cmd] %s.%s = %d", path, field, value);
        }
        case CMD_TYPE_FLOAT: {
            new Float:value;
            if(cfg_GetFloat(config, field, value)) printf("[cmd] %s.%s = %f", path, field, value);
        }
        case CMD_TYPE_BOOL: {
            new bool:value;
            if(cfg_GetBool(config, field, value)) printf("[cmd] %s.%s = %s", path, field, value ? ("true") : ("false"));
        }
        case CMD_TYPE_STRING: {
            new value[CMD_MAX_VALUE];
            if(cfg_GetString(config, field, value)) printf("[cmd] %s.%s = \"%s\"", path, field, value);
        }
    }
}

static Cmd_Set(const params[])
{
    new path[CMD_MAX_PATH], type[8], field[CMD_MAX_FIELD], value[CMD_MAX_VALUE];

    // el ultimo s[] toma el resto de la linea: los strings pueden tener espacios
    if(sscanf(params, "s[128]s[8]s[64]s[256]", path, type, field, value)) {
        print("[cmd] uso: cfg_set <ruta> <tipo> <campo> <valor>");
        return;
    }

    new E_CMD_TYPE:t = Cmd_ParseType(type);
    if(t == CMD_TYPE_INVALID) {
        return;
    }

    // se valida el valor antes de abrir la ruta, para no crear archivos u objetos por un error de tipeo
    new intValue, Float:floatValue, bool:boolValue;
    switch(t) {
        case CMD_TYPE_INT: {
            if(sscanf(value, "i", intValue)) {
                printf("[cmd] \"%s\" no es un int", value);
                return;
            }
        }
        case CMD_TYPE_FLOAT: {
            if(sscanf(value, "f", floatValue)) {
                printf("[cmd] \"%s\" no es un float", value);
                return;
            }
        }
        case CMD_TYPE_BOOL: {
            if(!Cmd_ParseBool(value, boolValue)) {
                printf("[cmd] \"%s\" no es un bool (true, false, 1 o 0)", value);
                return;
            }
        }
    }

    new Config:config = Cmd_ResolvePath(path, true);
    if(config == INVALID_CONFIG) {
        return;
    }

    new bool:ok;
    switch(t) {
        case CMD_TYPE_INT:      ok = cfg_SetInt(config, field, intValue);
        case CMD_TYPE_FLOAT:    ok = cfg_SetFloat(config, field, floatValue);
        case CMD_TYPE_BOOL:     ok = cfg_SetBool(config, field, boolValue);
        case CMD_TYPE_STRING:   ok = cfg_SetString(config, field, value);
    }

    printf("[cmd] %s.%s %s", path, field, ok ? ("guardado") : ("no se pudo guardar"));
}

static Cmd_Has(const params[])
{
    new path[CMD_MAX_PATH], field[CMD_MAX_FIELD];
    if(sscanf(params, "s[128]s[64]", path, field)) {
        print("[cmd] uso: cfg_has <ruta> <campo>");
        return;
    }

    new Config:config = Cmd_ResolvePath(path, false);
    if(config != INVALID_CONFIG) {
        printf("[cmd] %s.%s %s", path, field, cfg_HasField(config, field) ? ("existe") : ("no existe"));
    }
}

static Cmd_Reload(const params[])
{
    new path[CMD_MAX_PATH];
    if(sscanf(params, "s[128]", path)) {
        print("[cmd] uso: cfg_reload <ruta>");
        return;
    }

    new Config:config = Cmd_ResolvePath(path, false);
    if(config != INVALID_CONFIG) {
        printf("[cmd] %s %s", path, cfg_Reload(config) ? ("releido") : ("no se pudo releer, se conservan los valores anteriores"));
    }
}

static Cmd_Close(const params[])
{
    new path[CMD_MAX_PATH];
    if(sscanf(params, "s[128]", path)) {
        print("[cmd] uso: cfg_close <ruta>");
        return;
    }

    new Config:config = Cmd_ResolvePath(path, false);
    if(config != INVALID_CONFIG) {
        cfg_Close(config);
        printf("[cmd] %s cerrado", path);
    }
}

static Cmd_Create(const params[])
{
    new path[CMD_MAX_PATH];
    if(sscanf(params, "s[128]", path)) {
        print("[cmd] uso: cfg_create <ruta>");
        return;
    }

    if(Cmd_ResolvePath(path, false, true) != INVALID_CONFIG) {
        printf("[cmd] %s ya existe", path);
        return;
    }

    if(Cmd_ResolvePath(path, true) != INVALID_CONFIG) {
        printf("[cmd] %s creado", path);
    }
}

public OnRconCommand(cmd[])
{
    new name[16], params[CMD_MAX_PATH + CMD_MAX_FIELD + CMD_MAX_VALUE];
    if(sscanf(cmd, "s[16]S()[448]", name, params)) {
        return 0;
    }

    if(!strcmp(name, "cfg_help"))           Cmd_Help();
    else if(!strcmp(name, "cfg_list"))      Cmd_List();
    else if(!strcmp(name, "cfg_create"))    Cmd_Create(params);
    else if(!strcmp(name, "cfg_cat"))       Cmd_Cat(params);
    else if(!strcmp(name, "cfg_get"))       Cmd_Get(params);
    else if(!strcmp(name, "cfg_set"))       Cmd_Set(params);
    else if(!strcmp(name, "cfg_has"))       Cmd_Has(params);
    else if(!strcmp(name, "cfg_reload"))    Cmd_Reload(params);
    else if(!strcmp(name, "cfg_close"))     Cmd_Close(params);
    else if(!strcmp(name, "cfg_test"))      RunTests();
    else return 0;

    return 1;
}

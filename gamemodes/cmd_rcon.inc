/*
    COMANDOS RCON

    Se escriben en la consola del servidor (cfg_help los lista). Usan las rutas y funciones de easyconfig_editor.inc.
    cfg_create y cfg_set crean lo que falte; el resto de los comandos no crea archivos ni objetos.
*/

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
    print("  en el juego: /cfg [ruta] (con /rcon login)");
}

// tipo de un comando; imprime el error si no es valido
static CFG_TYPE:Cmd_ParseTypeOrError(const type[])
{
    new CFG_TYPE:t = cfg_ParseType(type);
    if(t == CFG_TYPE_NONE) {
        printf("[cmd] tipo invalido \"%s\" (int, float, bool o string)", type);
    }
    return t;
}

static Cmd_List()
{
    new name[CFG_EDITOR_MAX_PATH], count;

    for(new Config:i; i < Config:MAX_CONFIG_FILES; i++) {
        if(!cfg_IsValid(i)) {
            continue;
        }

        cfg_GetFullName(i, name);
        printf("  %d: %s", _:i, name);
        count++;
    }
    printf("[cmd] %d configuraciones abiertas", count);
}

static Cmd_Cat(const params[])
{
    new name[MAX_CONFIG_FILE_NAME], file[CFG_EDITOR_MAX_PATH], line[CFG_EDITOR_MAX_VALUE];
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
    new path[CFG_EDITOR_MAX_PATH], type[8], field[CFG_EDITOR_MAX_FIELD];
    if(sscanf(params, "s[128]s[8]s[64]", path, type, field)) {
        print("[cmd] uso: cfg_get <ruta> <tipo> <campo>");
        return;
    }

    new CFG_TYPE:t = Cmd_ParseTypeOrError(type);
    if(t == CFG_TYPE_NONE) {
        return;
    }

    new Config:config = cfg_ResolvePath(path, false);
    if(config == INVALID_CONFIG) {
        return;
    }

    // sin default: si el campo falta o es de otro tipo, easyconfig imprime el motivo
    switch(t) {
        case CFG_TYPE_INT: {
            new value;
            if(cfg_GetInt(config, field, value)) printf("[cmd] %s.%s = %d", path, field, value);
        }
        case CFG_TYPE_FLOAT: {
            new Float:value;
            if(cfg_GetFloat(config, field, value)) printf("[cmd] %s.%s = %f", path, field, value);
        }
        case CFG_TYPE_BOOL: {
            new bool:value;
            if(cfg_GetBool(config, field, value)) printf("[cmd] %s.%s = %s", path, field, value ? ("true") : ("false"));
        }
        case CFG_TYPE_STRING: {
            new value[CFG_EDITOR_MAX_VALUE];
            if(cfg_GetString(config, field, value)) printf("[cmd] %s.%s = \"%s\"", path, field, value);
        }
    }
}

static Cmd_Set(const params[])
{
    new path[CFG_EDITOR_MAX_PATH], type[8], field[CFG_EDITOR_MAX_FIELD], value[CFG_EDITOR_MAX_VALUE];

    // el ultimo s[] toma el resto de la linea: los strings pueden tener espacios
    if(sscanf(params, "s[128]s[8]s[64]s[256]", path, type, field, value)) {
        print("[cmd] uso: cfg_set <ruta> <tipo> <campo> <valor>");
        return;
    }

    new CFG_TYPE:t = Cmd_ParseTypeOrError(type);
    if(t == CFG_TYPE_NONE) {
        return;
    }

    // se valida el valor antes de abrir la ruta, para no crear archivos u objetos por un error de tipeo
    if(!cfg_IsValidValue(t, value)) {
        printf("[cmd] \"%s\" no es un %s valido%s", value, type, (t == CFG_TYPE_BOOL) ? (" (true, false, 1 o 0)") : (""));
        return;
    }

    new Config:config = cfg_ResolvePath(path, true);
    if(config == INVALID_CONFIG) {
        return;
    }

    printf("[cmd] %s.%s %s", path, field, cfg_SetValueFromString(config, field, t, value) ? ("guardado") : ("no se pudo guardar"));
}

static Cmd_Has(const params[])
{
    new path[CFG_EDITOR_MAX_PATH], field[CFG_EDITOR_MAX_FIELD];
    if(sscanf(params, "s[128]s[64]", path, field)) {
        print("[cmd] uso: cfg_has <ruta> <campo>");
        return;
    }

    new Config:config = cfg_ResolvePath(path, false);
    if(config != INVALID_CONFIG) {
        printf("[cmd] %s.%s %s", path, field, cfg_HasField(config, field) ? ("existe") : ("no existe"));
    }
}

static Cmd_Reload(const params[])
{
    new path[CFG_EDITOR_MAX_PATH];
    if(sscanf(params, "s[128]", path)) {
        print("[cmd] uso: cfg_reload <ruta>");
        return;
    }

    new Config:config = cfg_ResolvePath(path, false);
    if(config != INVALID_CONFIG) {
        printf("[cmd] %s %s", path, cfg_Reload(config) ? ("releido") : ("no se pudo releer, se conservan los valores anteriores"));
    }
}

static Cmd_Close(const params[])
{
    new path[CFG_EDITOR_MAX_PATH];
    if(sscanf(params, "s[128]", path)) {
        print("[cmd] uso: cfg_close <ruta>");
        return;
    }

    new Config:config = cfg_ResolvePath(path, false);
    if(config != INVALID_CONFIG) {
        cfg_Close(config);
        printf("[cmd] %s cerrado", path);
    }
}

static Cmd_Create(const params[])
{
    new path[CFG_EDITOR_MAX_PATH];
    if(sscanf(params, "s[128]", path)) {
        print("[cmd] uso: cfg_create <ruta>");
        return;
    }

    // primero sin crear y sin mensajes, para avisar si ya existia
    if(cfg_ResolvePath(path, false, true) != INVALID_CONFIG) {
        printf("[cmd] %s ya existe", path);
        return;
    }

    if(cfg_ResolvePath(path, true) != INVALID_CONFIG) {
        printf("[cmd] %s creado", path);
    }
}

public OnRconCommand(cmd[])
{
    new name[16], params[CFG_EDITOR_MAX_PATH + CFG_EDITOR_MAX_FIELD + CFG_EDITOR_MAX_VALUE];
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

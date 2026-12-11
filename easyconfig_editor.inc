/*
    easyConfig - editor (modulo opcional)

    Ver y editar configuraciones en el juego con dialogos. Una ruta "archivo.clave.clave" muestra los campos de
    esa configuracion: un objeto se abre como otra configuracion, un valor abre un dialogo para editarlo.
    Si la ruta termina en un valor ("archivo.clave.campo"), se edita directo.

    Incluir despues de easyconfig.inc. Depende de sscanf y easyDialog, y de Pawn.CMD para el comando /cfg.

    Opciones (antes del include):
        CFG_EDITOR_NO_COMMAND   no crea /cfg. El gamemode llama cfg_ShowEditor desde su propio comando,
                                con su propio chequeo de permisos (/cfg solo pide IsPlayerAdmin).
*/

#if defined _easyconfig_editor_included
    #endinput
#endif
#define _easyconfig_editor_included

#if !defined _easyconfig_included
    #error "easyconfig_editor.inc va despues de easyconfig.inc"
#endif

#if !defined _INC_SSCANF
    #tryinclude <sscanf2>
    #if !defined _INC_SSCANF
        #error "easyconfig_editor needs sscanf2.inc"
    #endif
#endif

#if !defined _easyDialog_included
    #tryinclude <easyDialog>
    #if !defined _easyDialog_included
        #error "easyconfig_editor needs easyDialog.inc"
    #endif
#endif

#if !defined CFG_EDITOR_NO_COMMAND && !defined PAWNCMD_INC_
    #tryinclude <Pawn.CMD>
    #if !defined PAWNCMD_INC_
        #error "easyconfig_editor needs Pawn.CMD.inc (o definir CFG_EDITOR_NO_COMMAND)"
    #endif
#endif


// largos maximos de una ruta ("archivo.clave.clave"), un nombre de campo y un valor como texto
#define CFG_EDITOR_MAX_PATH     (128)
#define CFG_EDITOR_MAX_FIELD    (64)
#define CFG_EDITOR_MAX_VALUE    (256)

// largo maximo de un valor en la tabla; los mas largos se cortan con "..."
#if !defined CFG_EDITOR_VALUE_LEN
    #define CFG_EDITOR_VALUE_LEN    (40)
#endif

#if !defined CFG_EDITOR_COLOR_INFO
    #define CFG_EDITOR_COLOR_INFO   (0x33CCFFFF)
#endif

#if !defined CFG_EDITOR_COLOR_ERROR
    #define CFG_EDITOR_COLOR_ERROR  (0xFF6347FF)
#endif


/*
    API
*/

// muestra el editor: sin ruta, la lista de archivos abiertos. no chequea permisos.
forward cfg_ShowEditor(playerid, const path[] = "");

/*
    abre la configuracion de una ruta "archivo.clave.clave". con create = false no crea archivos ni objetos.
    con quiet = true no imprime por que fallo. retorna INVALID_CONFIG si la ruta no existe o algo no es un objeto.
*/
forward Config:cfg_ResolvePath(const path[], bool:create, bool:quiet = false);

// "int", "float", "bool" o "string" (sin distinguir mayusculas). CFG_TYPE_NONE si no es ninguno.
forward CFG_TYPE:cfg_ParseType(const type[]);

// nombre de un tipo para mostrar ("int", "objeto", ...)
forward cfg_GetTypeName(CFG_TYPE:type, output[], const size = sizeof(output));

// "true"/"1" o "false"/"0"
forward bool:cfg_ParseBool(const value[], &bool:output);

// true si el texto `value` es un valor valido de tipo `type`
forward bool:cfg_IsValidValue(CFG_TYPE:type, const value[]);

// escribe un valor dado como texto. false si no es valido para `type` o si no se pudo guardar.
forward bool:cfg_SetValueFromString(Config:config, const field[], CFG_TYPE:type, const value[]);

// valor de un campo como texto, para mostrarlo ("50.5", "true", "{3 campos}", ...)
forward cfg_FormatValue(Config:config, const field[], output[], const size = sizeof(output));


/*
    Rutas, tipos y valores
*/

stock CFG_TYPE:cfg_ParseType(const type[])
{
    if(!strcmp(type, "int", true))      return CFG_TYPE_INT;
    if(!strcmp(type, "float", true))    return CFG_TYPE_FLOAT;
    if(!strcmp(type, "bool", true))     return CFG_TYPE_BOOL;
    if(!strcmp(type, "string", true))   return CFG_TYPE_STRING;
    return CFG_TYPE_NONE;
}

stock cfg_GetTypeName(CFG_TYPE:type, output[], const size = sizeof(output))
{
    static const names[CFG_TYPE][] = {"-", "int", "float", "bool", "string", "objeto", "array", "null"};

    output[0] = EOS;
    strcat(output, names[type], size);
}

stock bool:cfg_ParseBool(const value[], &bool:output)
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

stock bool:cfg_IsValidValue(CFG_TYPE:type, const value[])
{
    new intValue, Float:floatValue, bool:boolValue;

    switch(type) {
        case CFG_TYPE_INT:      return !sscanf(value, "i", intValue);
        case CFG_TYPE_FLOAT:    return !sscanf(value, "f", floatValue);
        case CFG_TYPE_BOOL:     return cfg_ParseBool(value, boolValue);
        case CFG_TYPE_STRING:   return true;
    }
    return false;
}

stock bool:cfg_SetValueFromString(Config:config, const field[], CFG_TYPE:type, const value[])
{
    if(!cfg_IsValidValue(type, value)) {
        return false;
    }

    new intValue, Float:floatValue, bool:boolValue;
    switch(type) {
        case CFG_TYPE_INT: {
            sscanf(value, "i", intValue);
            return cfg_SetInt(config, field, intValue);
        }
        case CFG_TYPE_FLOAT: {
            sscanf(value, "f", floatValue);
            return cfg_SetFloat(config, field, floatValue);
        }
        case CFG_TYPE_BOOL: {
            cfg_ParseBool(value, boolValue);
            return cfg_SetBool(config, field, boolValue);
        }
        case CFG_TYPE_STRING: {
            return cfg_SetString(config, field, value);
        }
    }
    return false;
}

stock cfg_FormatValue(Config:config, const field[], output[], const size = sizeof(output))
{
    switch(cfg_GetFieldType(config, field)) {
        case CFG_TYPE_INT: {
            new value;
            cfg_GetInt(config, field, value);
            format(output, size, "%d", value);
        }
        case CFG_TYPE_FLOAT: {
            new Float:value, len;
            cfg_GetFloat(config, field, value);
            format(output, size, "%f", value);

            // se borran los ceros del final, dejando al menos un decimal ("50.5", no "50.500000")
            len = strlen(output);
            while(len > 2 && output[len - 1] == '0' && output[len - 2] != '.') {
                output[--len] = EOS;
            }
        }
        case CFG_TYPE_BOOL: {
            new bool:value;
            cfg_GetBool(config, field, value);
            format(output, size, value ? ("true") : ("false"));
        }
        case CFG_TYPE_STRING: {
            cfg_GetString(config, field, output, .size = size);
        }
        case CFG_TYPE_OBJECT: {
            new Config:child;
            if(cfg_GetNode(config, field, child, false)) {
                format(output, size, "{%d campos}", cfg_GetFieldCount(child));
            } else {
                format(output, size, "{...}");
            }
        }
        case CFG_TYPE_ARRAY:    format(output, size, "[...]");
        case CFG_TYPE_NULL:     format(output, size, "null");
        default:                output[0] = EOS;
    }
}

stock Config:cfg_ResolvePath(const path[], bool:create, bool:quiet = false)
{
    new part[MAX_CONFIG_FILE_NAME], file[CFG_EDITOR_MAX_PATH], start, end, len = strlen(path), Config:config = INVALID_CONFIG;

    do {
        end = strfind(path, ".", false, start);
        if(end == -1) {
            end = len;
        }

        if(end - start <= 0 || end - start >= MAX_CONFIG_FILE_NAME) {
            if(!quiet) printf("[easyConfig] ruta invalida \"%s\": cada parte tiene entre 1 y %d caracteres", path, MAX_CONFIG_FILE_NAME - 1);
            return INVALID_CONFIG;
        }
        strmid(part, path, start, end);

        if(config == INVALID_CONFIG) {
            format(file, sizeof(file), CFG_DIRECTORY "%s" CFG_EXTENSION, part);
            if(!create && !fexist(file)) {
                if(!quiet) printf("[easyConfig] no existe el archivo \"%s\"", file);
                return INVALID_CONFIG;
            }

            config = cfg_File(part);
            if(config == INVALID_CONFIG) {
                return INVALID_CONFIG;
            }
        }
        else {
            // se mira el tipo antes, para que cfg_GetNode no imprima su error por un campo que es un valor
            new CFG_TYPE:type = cfg_GetFieldType(config, part);
            if(type != CFG_TYPE_NONE && type != CFG_TYPE_OBJECT) {
                if(!quiet) printf("[easyConfig] ruta \"%s\": \"%s\" no es un objeto", path, part);
                return INVALID_CONFIG;
            }

            if(!cfg_GetNode(config, part, config, create)) {
                if(!quiet) printf("[easyConfig] ruta \"%s\": no existe \"%s\"", path, part);
                return INVALID_CONFIG;
            }
        }

        start = end + 1;
    } while(start < len);

    return config;
}


/*
    Dialogos
*/

// configuracion que muestra el dialogo de cada jugador, y campo que esta editando
static Config:s_EditorConfig[MAX_PLAYERS] = {INVALID_CONFIG, ...};
static s_EditorField[MAX_PLAYERS][CFG_EDITOR_MAX_FIELD];
static CFG_TYPE:s_EditorFieldType[MAX_PLAYERS];

static cfg_EditorError(playerid, const message[])
{
    new string[144];
    format(string, sizeof(string), "[cfg] %s", message);
    SendClientMessage(playerid, CFG_EDITOR_COLOR_ERROR, string);
}

// los valores van en una tabla: tabs y saltos de linea romperian las columnas
static cfg_SanitizeCell(text[], const maxlen)
{
    for(new i; text[i] != EOS; i++) {
        if(text[i] == '\t' || text[i] == '\n' || text[i] == '\r') {
            text[i] = ' ';
        }
    }

    if(strlen(text) > maxlen) {
        text[maxlen - 3] = EOS;
        strcat(text, "...", maxlen + 1);
    }
}

// lista de archivos abiertos (configuraciones sin padre)
static cfg_ShowOpenFiles(playerid)
{
    // static: un buffer asi de grande en la pila desborda la pila del AMX
    static info[2048];
    new name[MAX_CONFIG_FILE_NAME], count;

    info[0] = EOS;

    for(new Config:i; i < Config:MAX_CONFIG_FILES; i++) {
        if(!cfg_IsValid(i) || cfg_GetParent(i) != INVALID_CONFIG) {
            continue;
        }

        cfg_GetName(i, name);
        strcat(info, name);
        strcat(info, "\n");
        count++;
    }

    if(count == 0) {
        cfg_EditorError(playerid, "No hay archivos abiertos. Indicar una ruta: archivo o archivo.clave.campo");
        return;
    }

    Dialog_Show(playerid, CfgEditorFiles, DIALOG_STYLE_LIST, "Configuraciones abiertas", info, "Abrir", "Cerrar");
}

// tabla con los campos de una configuracion. con padre, la primera fila vuelve atras.
static cfg_ShowConfigTable(playerid, Config:config)
{
    // static: un buffer asi de grande en la pila desborda la pila del AMX
    static info[4096];
    info = "Campo\tTipo\tValor\n";

    new
        line[CFG_EDITOR_MAX_FIELD + CFG_EDITOR_VALUE_LEN + 16],
        field[CFG_EDITOR_MAX_FIELD],
        type[8],
        value[CFG_EDITOR_MAX_VALUE],
        caption[64],
        count = cfg_GetFieldCount(config)
    ;

    s_EditorConfig[playerid] = config;

    if(cfg_GetParent(config) != INVALID_CONFIG) {
        strcat(info, "..\t\t(volver)\n");
    }

    for(new i; i < count; i++) {
        cfg_GetFieldName(config, i, field);
        cfg_GetTypeName(cfg_GetFieldType(config, field), type);
        cfg_FormatValue(config, field, value);
        cfg_SanitizeCell(value, CFG_EDITOR_VALUE_LEN);

        format(line, sizeof(line), "%s\t%s\t%s\n", field, type, value);

        // un dialogo tiene un tope de texto: los campos que no entran no se muestran
        if(strlen(info) + strlen(line) >= sizeof(info) - 16) {
            strcat(info, "(...)\t\t\n");
            break;
        }
        strcat(info, line);
    }

    if(count == 0) {
        strcat(info, "(vacio)\t\t\n");
    }

    cfg_GetFullName(config, caption);
    Dialog_Show(playerid, CfgEditorView, DIALOG_STYLE_TABLIST_HEADERS, caption, info, "Abrir", "Cerrar");
}

// dialogo para editar un valor. `error` va arriba del texto (por ejemplo, despues de un valor invalido).
static cfg_ShowEditField(playerid, Config:config, const field[], const error[] = "")
{
    // `field` puede ser el mismo s_EditorField[playerid] (al reabrir tras un valor invalido): se copia antes de pisarlo
    new fieldCopy[CFG_EDITOR_MAX_FIELD];
    strcat(fieldCopy, field);

    new
        CFG_TYPE:type = cfg_GetFieldType(config, fieldCopy),
        caption[64],
        typeName[8],
        value[CFG_EDITOR_MAX_VALUE],
        info[CFG_EDITOR_MAX_VALUE + 160]
    ;

    s_EditorConfig[playerid] = config;
    s_EditorFieldType[playerid] = type;
    s_EditorField[playerid] = fieldCopy;

    cfg_GetFullName(config, caption);
    strcat(caption, ".");
    strcat(caption, fieldCopy);

    cfg_FormatValue(config, fieldCopy, value);

    if(type == CFG_TYPE_BOOL) {
        format(info, sizeof(info), "true%s\nfalse%s", !strcmp(value, "true") ? (" (actual)") : (""), !strcmp(value, "false") ? (" (actual)") : (""));
        Dialog_Show(playerid, CfgEditorBool, DIALOG_STYLE_LIST, caption, info, "Guardar", "Volver");
        return;
    }

    cfg_GetTypeName(type, typeName);
    format(info, sizeof(info), "%s{FFFFFF}Tipo: %s\nValor actual: %s\n\nNuevo valor:", error, typeName, value);
    Dialog_Show(playerid, CfgEditorEdit, DIALOG_STYLE_INPUT, caption, info, "Guardar", "Volver");
}

// abre un campo de `config`: un objeto se muestra como configuracion, un valor se edita
static cfg_OpenEditorField(playerid, Config:config, const field[])
{
    switch(cfg_GetFieldType(config, field)) {
        case CFG_TYPE_OBJECT: {
            new Config:child;
            if(cfg_GetNode(config, field, child, false)) {
                cfg_ShowConfigTable(playerid, child);
            } else {
                // cfg_GetNode limita el largo de la clave a MAX_CONFIG_FILE_NAME
                cfg_EditorError(playerid, "No se pudo abrir el objeto (clave demasiado larga?).");
                cfg_ShowConfigTable(playerid, config);
            }
        }
        case CFG_TYPE_INT, CFG_TYPE_FLOAT, CFG_TYPE_BOOL, CFG_TYPE_STRING: {
            cfg_ShowEditField(playerid, config, field);
        }
        case CFG_TYPE_ARRAY, CFG_TYPE_NULL: {
            cfg_EditorError(playerid, "Los arrays y null no se pueden editar desde el dialogo.");
            cfg_ShowConfigTable(playerid, config);
        }
        default: {
            cfg_EditorError(playerid, "El campo ya no existe.");
            cfg_ShowConfigTable(playerid, config);
        }
    }
}

stock cfg_ShowEditor(playerid, const path[] = "")
{
    if(isnull(path)) {
        cfg_ShowOpenFiles(playerid);
        return;
    }

    new Config:config = cfg_ResolvePath(path, false, true);
    if(config != INVALID_CONFIG) {
        cfg_ShowConfigTable(playerid, config);
        return;
    }

    // no es una configuracion: todo hasta el ultimo punto tiene que serlo, y lo de despues un campo
    new dot = -1, len = strlen(path);
    for(new i = len - 1; i >= 0; i--) {
        if(path[i] == '.') {
            dot = i;
            break;
        }
    }

    if(dot <= 0 || dot == len - 1) {
        cfg_EditorError(playerid, "No existe esa configuracion.");
        return;
    }

    new parent[CFG_EDITOR_MAX_PATH], field[CFG_EDITOR_MAX_FIELD];
    strmid(parent, path, 0, dot);
    strmid(field, path, dot + 1, len);

    config = cfg_ResolvePath(parent, false, true);
    if(config == INVALID_CONFIG) {
        cfg_EditorError(playerid, "No existe esa configuracion.");
        return;
    }

    if(!cfg_HasField(config, field)) {
        cfg_EditorError(playerid, "No existe ese campo.");
        return;
    }

    cfg_OpenEditorField(playerid, config, field);
}


#if !defined CFG_EDITOR_NO_COMMAND
    cmd:cfg(playerid, params[])
    {
        if(!IsPlayerAdmin(playerid)) {
            cfg_EditorError(playerid, "Necesitas iniciar sesion en RCON (/rcon login).");
            return 1;
        }

        cfg_ShowEditor(playerid, params);
        return 1;
    }
#endif

Dialog:CfgEditorFiles(playerid, response, listitem, inputtext[])
{
    #pragma unused listitem

    if(response) {
        // inputtext es el nombre de la fila elegida
        cfg_ShowEditor(playerid, inputtext);
    }
    return 1;
}

Dialog:CfgEditorView(playerid, response, listitem, inputtext[])
{
    #pragma unused inputtext

    new Config:config = s_EditorConfig[playerid];

    if(!response) {
        return 1;
    }

    if(!cfg_IsValid(config)) {
        cfg_EditorError(playerid, "La configuracion se cerro.");
        return 1;
    }

    // fila "..": vuelve a la configuracion padre
    new Config:parent = cfg_GetParent(config);
    if(parent != INVALID_CONFIG) {
        if(listitem == 0) {
            cfg_ShowConfigTable(playerid, parent);
            return 1;
        }
        listitem--;
    }

    // "(vacio)" o "(...)": no son campos
    new field[CFG_EDITOR_MAX_FIELD];
    if(!cfg_GetFieldName(config, listitem, field)) {
        cfg_ShowConfigTable(playerid, config);
        return 1;
    }

    cfg_OpenEditorField(playerid, config, field);
    return 1;
}

Dialog:CfgEditorEdit(playerid, response, listitem, inputtext[])
{
    #pragma unused listitem

    new Config:config = s_EditorConfig[playerid];

    if(!cfg_IsValid(config)) {
        cfg_EditorError(playerid, "La configuracion se cerro.");
        return 1;
    }

    if(!response) {
        cfg_ShowConfigTable(playerid, config);
        return 1;
    }

    // easyDialog manda "\1" cuando el texto esta vacio
    new value[CFG_EDITOR_MAX_VALUE];
    if(!isnull(inputtext)) {
        strcat(value, inputtext);
    }

    if(!cfg_IsValidValue(s_EditorFieldType[playerid], value)) {
        cfg_ShowEditField(playerid, config, s_EditorField[playerid], "{FF6347}Valor invalido.\n\n");
        return 1;
    }

    if(!cfg_SetValueFromString(config, s_EditorField[playerid], s_EditorFieldType[playerid], value)) {
        cfg_EditorError(playerid, "No se pudo guardar (ver la consola).");
    }

    cfg_ShowConfigTable(playerid, config);
    return 1;
}

Dialog:CfgEditorBool(playerid, response, listitem, inputtext[])
{
    #pragma unused inputtext

    new Config:config = s_EditorConfig[playerid];

    if(!cfg_IsValid(config)) {
        cfg_EditorError(playerid, "La configuracion se cerro.");
        return 1;
    }

    if(response && !cfg_SetBool(config, s_EditorField[playerid], listitem == 0)) {
        cfg_EditorError(playerid, "No se pudo guardar (ver la consola).");
    }

    cfg_ShowConfigTable(playerid, config);
    return 1;
}

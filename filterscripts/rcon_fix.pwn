// SA-MP 0.3.7 solo llama OnRconCommand en el gamemode si algun filterscript tambien lo define.
// Retorna 0 para que el comando siga hasta el gamemode (test.pwn).
#include <a_samp>

public OnRconCommand(cmd[])
{
    return 0;
}

#include "common.h"
#include "encode.h"
#include "decode.h"


int main(int argc, char *argv[])
{
    EncodeInfo encodeInfo;
    DecodeInfo decodeInfo;

    if( argc == 1 )
    {
	printf("Error: Not enough arguments!\n");
    printf("For Encoding:\n");
    printf("./a.out -e [Source image file] [Secret message file] [Encoded image file (Optional)]\n");
    printf("For Decoding:\n");
    printf("./a.out -d [Encoded image file] [Decoded message file (Optional)]\n");    
	return 0;
    }

    int opr = check_operation(argv[1]);

    if( opr == encode )
    {
	if( argc < 4 || argc > 5 )
	{
	    printf("Error: Not valid number of arguments!\n");
        printf("For Encoding:\n");
        printf("./a.out -e [Source image file] [Secret message file] [Encoded image file (Optional)]\n");	    
	    return 0;
	}
        // Perform Encoding 
        do_encoding(argv, &encodeInfo);
    }

    else if( opr == decode )
    {
	if( argc < 3 || argc > 4 )	
	{
	    printf("Error: Not valid number of arguments!\n");
        printf("For Decoding:\n");
        printf("./a.out -d [Encoded image file] [Decoded message file (Optional)]\n");  
	    return 0;
	}
        // Perform decoding
        do_decoding(argv, &decodeInfo);
    }

    return 0;
}

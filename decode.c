#include "common.h"
#include "decode.h"

Status validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    // Check if the image is a bmp file
    if(strstr(argv[2],".bmp") != NULL)
    {
        strcpy(decInfo->stego_name, argv[2]);
        printf("File is .bmp\n");
    }

    else
    {
        printf("Error: Image needs to be a bmp file!\n");
        return failure;
    }

    // Output file validation
    if(argv[3] == NULL)
    {
        // Give a default file name if not given by user
        strcpy(decInfo->output_secret_fname, "decoded");
    }

    // Check if the output file name given by user has extension
    // If it does then remove the extension and store 
    else if(strchr(argv[3], '.') != NULL)
    {
        char *ptr = strchr(argv[3], '.');
        strncpy(decInfo->output_secret_fname, argv[3], ptr - argv[3]);
        decInfo->output_secret_fname[ptr - argv[3]] = '\0';
    }

    else
    {
        strcpy(decInfo->output_secret_fname, argv[3]);
    }

    printf("Successfully Validated Arguments\n");
    return success;
}

Status do_decoding(char *argv[], DecodeInfo *decInfo)
{
    printf("-- Decoding Process Started --\n");

    if(validate_decode_args(argv, decInfo) == failure)
    {
        printf("Read and validation of arguments unsucessful!\n");
        return failure;
    }

    if(open_img_file(decInfo) == failure)
    return failure;

    if(decode_magic_string(MAGIC_STRING, decInfo) == failure)
    {
        printf("Failed to decode magic string!\n");
        return failure;
    }

    if(decode_secret_file_extn(decInfo) == failure)
    {
        printf("Failed to decode secret file extension!\n");
        return failure;
    }

    if(decode_secret_file_data(decInfo) == failure)
    {
        printf("Failed to decode secret file data!\n");
        return failure;
    }

    fclose(decInfo->stego_img);
    fclose(decInfo->secret_fname);

    printf("-- Decoding Done Sucecessfully --\n");    
    return success;    
}

Status open_img_file(DecodeInfo *decInfo)
{
    // Open the encoded image in read mode
    decInfo->stego_img = fopen(decInfo->stego_name, "rb");

    if (decInfo->stego_img == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_name);

    	return failure;
    }

    // Skip the bmp header
    fseek(decInfo->stego_img, 54, SEEK_SET);    

    printf("Opened %s\n", decInfo->stego_name);
    return success;
}

Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    printf("Decoding Magic String\n");

    char img_bytes[8]; // Buffer

    char magic_string_extracted[strlen(magic_string)+1];
    int i = 0;

    for(; i < strlen(magic_string) ; i++)
    {
        if(fread(img_bytes, 8, 1, decInfo->stego_img) == failure)
        return failure;

        magic_string_extracted[i] = decode_1byte_from_lsb(img_bytes);
    }

    magic_string_extracted[i] = '\0';

    printf("Done\n");

    // Comparing the decoded magic string with the magic string present with us
    if(strcmp(magic_string_extracted, magic_string) == 0)
    {
        printf("Magic Strings Matched\n");
        return success;
    }

    else
    return failure;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{

    printf("Decoding Secret File Extension\n");

    char img_buffer1[32];
    int extn_size;

    char img_buffer2[8];

    // Decode the extension size
    if(fread(img_buffer1, 32, 1, decInfo->stego_img) == failure)
    return failure;

    extn_size = decode_4byte_from_lsb(img_buffer1);

    char extn[extn_size + 1];

    // Decode the extension
    for(int i = 0; i < extn_size; i++)
    {
        if(fread(img_buffer2, 8, 1, decInfo->stego_img) == failure)
        return failure; 

        extn[i] = decode_1byte_from_lsb(img_buffer2);
    }

    extn[extn_size] = '\0';

    // Concatenate the decoded extension with the output file name
    strcat(decInfo->output_secret_fname, extn);

    printf("Done\n");

    // Open the decoded message file in write mode
    decInfo->secret_fname = fopen(decInfo->output_secret_fname, "wb");

    if (decInfo->secret_fname == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->output_secret_fname);

    	return failure;
    }    

    printf("Opened %s\n", decInfo->output_secret_fname);

    return success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    int secret_file_size;
    char img_buffer[32];

    char img_buffer2[8];
    char secret_data;

    printf("Decoding Secret File Size\n");

    // Extract the size of the secret message
    if(fread(img_buffer, 32, 1, decInfo->stego_img) == failure)
    return failure;

    secret_file_size = decode_4byte_from_lsb(img_buffer);

    printf("Done\n");

    printf("Decoding Secret Message\n");

    // Extract the secret message
    for(int i = 0; i < secret_file_size; i++)
    {
        if(fread(img_buffer2, 8, 1, decInfo->stego_img) == failure)
        return failure;

        secret_data = decode_1byte_from_lsb(img_buffer2);

        if(fwrite(&secret_data, 1, 1, decInfo->secret_fname) == failure)
        return failure;
    }

    printf("Done\n");
    return success;
}

char decode_1byte_from_lsb(char *buffer_8)
{
    char ch = 0;

    for(int i = 0; i < 8; i++)
    {
        ch = (ch << 1) | (buffer_8[i] & 1);
    }

    return ch;
}

int decode_4byte_from_lsb(char *buffer_32)
{
    int num = 0;

    for(int i = 0; i < 32; i++)
    {
        num = (num << 1) | (buffer_32[i] & 1);
    }

    return num;    
}

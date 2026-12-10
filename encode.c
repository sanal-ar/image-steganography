#include "common.h"
#include "encode.h"


/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
unsigned int get_image_size_for_bmp(FILE *fptr_image)
{
    unsigned int width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: success or failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    printf("Opening required files\n");

    // Open the source image file 
    encInfo->src_image_fptr = fopen(encInfo->src_image_fname, "rb");

    if (encInfo->src_image_fptr == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return failure;
    }

    printf("Opened %s\n", encInfo->src_image_fname);

    // Open the secret message file
    encInfo->secret_fptr = fopen(encInfo->secret_fname, "r");

    if (encInfo->secret_fptr == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return failure;
    }

    printf("Opened %s\n", encInfo->secret_fname);

    // Open the output encoding image file
    encInfo->output_image_fptr = fopen(encInfo->output_image_fname, "wb");

    if (encInfo->output_image_fptr == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->output_image_fname);

    	return failure;
    }

    printf("Opened %s\n", encInfo->output_image_fname);

    printf("Done\n");
    return success;
}

Opr_type check_operation(char *option)
{
    // Checking the option given in the command line argument

    if(strcmp(option, "-e") == 0)
    return encode;

    else if(strcmp(option, "-d") == 0)
    return decode;

    else
    return unsupported;
}

/* 
 * Validate the arguments
 * Open the files
 * Check if the image has capacity to encode information
 */
Status do_encoding(char *argv[], EncodeInfo *encInfo)
{
    printf("-- Encoding Process Started --\n");

    if(validate_encode_args(argv, encInfo) == failure)
    {
        printf("Read and Validation of arguments unsuccessful!\n");
        return failure;
    }

    if(open_files(encInfo) == failure)
    {
        printf("Failed to open files!\n");
        return failure;
    }

    if(check_capacity(encInfo) == failure)
    {
        printf("Not enough image capacity for encoding!\n");
        return failure;
    }

    if(copy_bmp_header(encInfo) == failure)
    {
        printf("Failed to copy header from source image!\n");
        return failure;
    }

    if(encode_magic_string(MAGIC_STRING, encInfo) == failure)
    {
        printf("Failed to encode magic string!\n");
        return failure;
    }

    if(encode_secret_file_extn(encInfo) == failure)
    {
        printf("Failed to encode secret file extension!\n");
        return failure;  
    }

    if(encode_secret_file_data(encInfo) == failure)
    {
        printf("Failed to encode secret file data!\n");
        return failure;
    }

    if(copy_remaining_img_data(encInfo) == failure)
    {
        printf("Failed to copy remaining source image data!\n");
        return failure;
    }

    fclose(encInfo->src_image_fptr);
    fclose(encInfo->secret_fptr);
    fclose(encInfo->output_image_fptr);

    printf("-- Encoding Done Successfully --\n");
    return success;
}

Status validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    // Check if the image is a bmp file
    if(strstr(argv[2],".bmp") != NULL)
    {
        encInfo->src_image_fname = argv[2];
        printf("Src file is .bmp\n");
    }
  
    else
    {
        printf("Error: Image needs to be a bmp file!\n");
        return failure;
    }

    // Validate the secret file extension
    if(strstr(argv[3], ".txt") != NULL || strstr(argv[3], ".c") != NULL || strstr(argv[3], ".sh") != NULL || strstr(argv[3], ".cpp") != NULL)
    {
        // Store the secret file name
        encInfo->secret_fname = argv[3];

        // Extracting and storing the extension
        strcpy(encInfo->secret_extn, strchr(encInfo->secret_fname, '.'));
    }

    else
    {
        printf("Error: Invalid secret file extension! (Valid Extensions: .txt .c .cpp .sh)\n");
        return failure;
    }

    // Output file validation
    if(argv[4] == NULL)
    {
        // Give a default file name if not given by user
        encInfo->output_image_fname = "stego.bmp";
        printf("Output file has not been mentioned. Creating %s as default\n", encInfo->output_image_fname);
    }

    // Check if the output file name given by user is bmp file or not 
    else if(strstr(argv[4], ".bmp") != NULL)
    {
        encInfo->output_image_fname = argv[4];
    }

    else
    {
        printf("Error: Output file needs to be .bmp\n");
        return failure;
    }

    return success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    printf("Checking for %s capacity to handle %s\n", encInfo->src_image_fname, encInfo->output_image_fname);

    unsigned int image_capacity = get_image_size_for_bmp(encInfo->src_image_fptr);

    encInfo->secret_file_size = get_file_size(encInfo->secret_fptr);

    encInfo->secret_extn_size = strlen(encInfo->secret_extn);

    // To Encode 1 byte of data, 8 image bytes required
    unsigned long int enc_size = ((encInfo->secret_file_size + encInfo->secret_extn_size + strlen(MAGIC_STRING) + 2 * sizeof(int)) * 8);

    if(image_capacity >= enc_size)
    {
        printf("Done. Found OK\n");
        return success;
    }

    else
    return failure;
}

unsigned int get_file_size(FILE *fptr)
{
    // Move the offset to the end of the file
    fseek(fptr, 0, SEEK_END);

    // Return the offset value
    return ftell(fptr);
}

Status encode_1byte_to_lsb(const char data, char *buffer_8)
{
    for(int i = 0; i < 8; i++)
    {
        buffer_8[i] = (buffer_8[i] & ~1)|(((unsigned char)data >> (7-i)) & 1); 
    }

    return success;
}

Status encode_4byte_to_lsb(const int data, char *buffer_32)
{
    for(int i = 0; i < 32; i++)
    {
        buffer_32[i] = (buffer_32[i] & ~1)|(((unsigned int)data >> (31-i)) & 1);   
    }

    return success;
}

Status copy_bmp_header(EncodeInfo *encInfo)
{
    char buffer[54];

    printf("Copying Image Header\n");

    // Bring the offset back to the beginning of the file (get_image_size_for_bmp() had moved the offset)
    rewind(encInfo->src_image_fptr);

    if(fread(buffer, 54, 1, encInfo->src_image_fptr) == failure)
    return failure;

    if(fwrite(buffer, 54, 1, encInfo->output_image_fptr) == failure)
    return failure;

    printf("Done\n");
    return success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char img_bytes[8];

    printf("Encoding Magic String Signature\n");

    for(int i = 0; i < strlen(magic_string); i++)
    {
        if(fread(img_bytes, 8, 1, encInfo->src_image_fptr) == failure)
        return failure;

        if(encode_1byte_to_lsb(magic_string[i], img_bytes) == failure)
        return failure;

        if(fwrite(img_bytes, 8, 1, encInfo->output_image_fptr) == failure)
        return failure;
    }

    printf("Done\n");
    return success;
}

Status encode_secret_file_extn(EncodeInfo *encInfo)
{
    printf("Encoding %s File Extension\n", encInfo->secret_fname);

    char img_buffer1[32];
    char img_buffer2[8];

    // Encode the extension size
    if(fread(img_buffer1, 32, 1, encInfo->src_image_fptr) == failure)
    return failure;

    if(encode_4byte_to_lsb(encInfo->secret_extn_size, img_buffer1) == failure)
    return failure;

    if(fwrite(img_buffer1, 32, 1, encInfo->output_image_fptr) == failure)
    return failure;

    // Encode the extension
    for(int i = 0; i < encInfo->secret_extn_size; i++)
    {
        if(fread(img_buffer2, 8, 1, encInfo->src_image_fptr) == failure)
        return failure; 

        if(encode_1byte_to_lsb(encInfo->secret_extn[i], img_buffer2) == failure)
        return failure;

        if(fwrite(img_buffer2, 8, 1, encInfo->output_image_fptr) == failure)
        return failure;
    }

    printf("Done\n");
    return success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    printf("Encoding %s File Size\n", encInfo->secret_fname);

    rewind(encInfo->secret_fptr);

    char img_buffer1[32];
    char img_buffer2[8];
    char secret_file_buffer;

    // Encode the secret file size
    if(fread(img_buffer1, 32, 1, encInfo->src_image_fptr) == failure)
    return failure;

    if(encode_4byte_to_lsb(encInfo->secret_file_size, img_buffer1) == failure)
    return failure;

    if(fwrite(img_buffer1, 32, 1, encInfo->output_image_fptr) == failure)
    return failure;

    printf("Done\n");

    // Encode the secret message

    printf("Encoding %s File Data\n", encInfo->secret_fname);

    for(int i = 0; i < encInfo->secret_file_size; i++)
    {
        if(fread(&secret_file_buffer, 1, 1, encInfo->secret_fptr) == failure)
        return failure; 

        if(fread(img_buffer2, 8, 1, encInfo->src_image_fptr) == failure)
        return failure; 

        if(encode_1byte_to_lsb(secret_file_buffer, img_buffer2) == failure)
        return failure;

        if(fwrite(img_buffer2, 8, 1, encInfo->output_image_fptr) == failure)
        return failure;
    }

    printf("Done\n");
    return success;
}

Status copy_remaining_img_data(EncodeInfo * encInfo)
{
    char img_buffer;

    printf("Copying Leftover Data\n");

    while(1)
    {
        if(fread(&img_buffer, 1, 1, encInfo->src_image_fptr) == failure)
        break;   

        if(fwrite(&img_buffer, 1, 1, encInfo->output_image_fptr) == failure)
        return failure;    
    }

    return success;
}

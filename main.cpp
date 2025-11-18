#include <iostream>
#include <memory>
#include <vector>

#include <arrow/api.h>
#include <arrow/io/api.h>
#include <arrow/ipc/api.h>
#include <parquet/arrow/writer.h>
#include <parquet/arrow/reader.h>

arrow::Status RunParquetExample() {
  // 创建示例数据
  arrow::Int64Builder int_builder;
  arrow::DoubleBuilder double_builder;
  arrow::StringBuilder string_builder;

  // 添加数据到列
  for (int i = 0; i < 100; ++i) {
    ARROW_RETURN_NOT_OK(int_builder.Append(i));
    ARROW_RETURN_NOT_OK(double_builder.Append(i * 1.5));
    ARROW_RETURN_NOT_OK(string_builder.Append("item_" + std::to_string(i)));
  }

  // 完成数组构建
  std::shared_ptr<arrow::Array> int_array;
  std::shared_ptr<arrow::Array> double_array;
  std::shared_ptr<arrow::Array> string_array;
  ARROW_RETURN_NOT_OK(int_builder.Finish(&int_array));
  ARROW_RETURN_NOT_OK(double_builder.Finish(&double_array));
  ARROW_RETURN_NOT_OK(string_builder.Finish(&string_array));

  // 创建Schema和表格
  auto schema = arrow::schema({
    arrow::field("id", arrow::int64()),
    arrow::field("value", arrow::float64()),
    arrow::field("name", arrow::utf8())
  });

  auto table = arrow::Table::Make(schema, {int_array, double_array, string_array});

  std::cout << "原始表格:" << std::endl;
  std::cout << "行数: " << table->num_rows() << ", 列数: " << table->num_columns() << std::endl;

  // 写入Parquet文件
  std::shared_ptr<arrow::io::FileOutputStream> outfile;
  ARROW_ASSIGN_OR_RAISE(outfile, arrow::io::FileOutputStream::Open("example_15.parquet"));

  // 配置写入属性
  std::shared_ptr<parquet::WriterProperties> writer_props =
    parquet::WriterProperties::Builder()
      .build();

  // 配置Arrow写入属性
  std::shared_ptr<parquet::ArrowWriterProperties> arrow_writer_props =
    parquet::ArrowWriterProperties::Builder().build();

  // 执行写入
  ARROW_RETURN_NOT_OK(parquet::arrow::WriteTable(
    *table, arrow::default_memory_pool(), outfile,
    table->num_rows(), writer_props, arrow_writer_props));

  std::cout << "成功写入Parquet文件: example_15.parquet" << std::endl;

  // 读取Parquet文件
  std::shared_ptr<arrow::io::ReadableFile> infile;
  ARROW_ASSIGN_OR_RAISE(infile, arrow::io::ReadableFile::Open("example_15.parquet"));

  // 使用FileReaderBuilder（推荐方式）
  std::unique_ptr<parquet::arrow::FileReader> reader;

  // 配置读取属性
  auto reader_props = parquet::ReaderProperties(arrow::default_memory_pool());


  // 配置Arrow读取属性
  auto arrow_reader_props = parquet::ArrowReaderProperties();
  arrow_reader_props.set_batch_size(1024); // 设置批次大小


  parquet::arrow::FileReaderBuilder reader_builder;
  ARROW_RETURN_NOT_OK(reader_builder.OpenFile("example_15.parquet",
                                             /*memory_map=*/false,
                                             reader_props));
  reader_builder.memory_pool(arrow::default_memory_pool());
  reader_builder.properties(arrow_reader_props);

  ARROW_ASSIGN_OR_RAISE(reader, reader_builder.Build());

  // 读取为Arrow表格
  std::shared_ptr<arrow::Table> read_table;
  ARROW_RETURN_NOT_OK(reader->ReadTable(&read_table));

  std::cout << "从Parquet读取的表格:" << std::endl;
  std::cout << "行数: " << read_table->num_rows() << ", 列数: " << read_table->num_columns() << std::endl;

  // 或者，使用批次读取以提高内存效率[citation:1]
  std::shared_ptr<::arrow::RecordBatchReader> batch_reader;
  ARROW_RETURN_NOT_OK(reader->GetRecordBatchReader(&batch_reader));

  int batch_count = 0;
  for (arrow::Result<std::shared_ptr<arrow::RecordBatch>> maybe_batch : *batch_reader) {
    if (!maybe_batch.ok()) {
      std::cerr << "读取批次失败: " << maybe_batch.status().ToString() << std::endl;
      continue;
    }

    auto batch = *maybe_batch;
    batch_count++;
    std::cout << "批次 " << batch_count << ": " << batch->num_rows() << " 行" << std::endl;
  }

  std::cout << "总共读取 " << batch_count << " 个批次" << std::endl;

  return arrow::Status::OK();
}

int main() {
  arrow::Status status = RunParquetExample();
  if (!status.ok()) {
    std::cerr << "Arrow Parquet示例出错: " << status.ToString() << std::endl;
    return 1;
  }

  std::cout << "示例执行成功!" << std::endl;
  return 0;
}
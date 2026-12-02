module qa_top;
    branch #(.VALUE(0)) left_instance();
    branch #(.VALUE(1)) right_instance();
    for (genvar index = -1; index < 2; index++) begin : lane
        leaf_index indexed_instance();
    end
    leaf_index array_inst[3:1]();
endmodule
